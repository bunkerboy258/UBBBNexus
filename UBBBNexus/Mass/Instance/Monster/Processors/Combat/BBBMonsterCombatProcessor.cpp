#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Combat/BBBMonsterCombatProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassSubsystem.h"
#include "BBBMonsterTruckCombatSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Input/LocalControl/Health/FBBBMonsterDamageLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehavior.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehaviorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterCombatFragment.h"
#include "GameFramework/Pawn.h"
#include "MassActorSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterGroundFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMobilityFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Movement/BBBMonsterLocomotionProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Movement/BBBMonsterAvoidanceProcessor.h"
#include "Components/PrimitiveComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterSpecialFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpecialDefinition.h"
#include "BBBWork/UBBBNexus/Combat/BBBHitReceiver.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"

UBBBMonsterCombatProcessor::UBBBMonsterCombatProcessor()
    : MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Collision;
    bRequiresGameThreadExecution = true;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Server | EProcessorExecutionFlags::Standalone);
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterAvoidanceProcessor::StaticClass()->GetFName());
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterLocomotionProcessor::StaticClass()->GetFName());
}

void UBBBMonsterCombatProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    MonsterQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterGroundFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterMobilityFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddRequirement<FBBBMonsterCombatFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterBehaviorFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterHealthFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddRequirement<FBBBMonsterSpecialFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
}

void UBBBMonsterCombatProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    UWorld* World = Context.GetWorld();
    FBBBMonsterProfileScope ProfileScope(World, EBBBMonsterProfileSlot::Combat);

    if (!ensureMsgf(World != nullptr, TEXT("[UBBBM]Monster combat requires a valid world")))
    {
        return;
    }

    // 同一批动作共用本次更新的时间 遍历顺序不影响计时
    const float WorldTime = World->GetTimeSeconds();
    auto* TruckCombat = World->GetSubsystem<UBBBMonsterTruckCombatSubsystem>();
    auto* Mass = World->GetSubsystem<UBBBMassSubsystem>();
    AActor* TruckTarget = TruckCombat ? TruckCombat->GetAttackTarget() : nullptr;
    const auto Sweep = TruckCombat ? TruckCombat->ConsumeRamSweep()
        : TOptional<UBBBMonsterTruckCombatSubsystem::FRamSweep>();

    MonsterQuery.ForEachEntityChunk(Context, [WorldTime, World, TruckCombat, Mass, TruckTarget, &Sweep](FMassExecutionContext& ChunkContext)
    {
        // 只处理已经进入攻击状态且冷却完成的实体
        const auto Transforms = ChunkContext.GetFragmentView<FTransformFragment>();
        const auto Actors = ChunkContext.GetFragmentView<FMassActorFragment>();
        const auto States = ChunkContext.GetFragmentView<FBBBMonsterBehaviorFragment>();
        const auto Grounds = ChunkContext.GetFragmentView<FBBBMonsterGroundFragment>();
        const auto Mobility = ChunkContext.GetFragmentView<FBBBMonsterMobilityFragment>();
        const auto Health = ChunkContext.GetFragmentView<FBBBMonsterHealthFragment>();
        const auto Networks = ChunkContext.GetFragmentView<FBBBMonsterNetworkFragment>();
        auto Combats = ChunkContext.GetMutableFragmentView<FBBBMonsterCombatFragment>();

        for (int32 Index = 0; Index < ChunkContext.GetNumEntities(); ++Index)
        {
            const FVector MonsterLocation = Transforms[Index].GetTransform().GetLocation();
            const auto* Definition = !Networks.IsEmpty() ? Networks[Index].Definition.Get() : nullptr;
            if (Sweep.IsSet() && Mass && Definition && !Definition->Special
                && !Health.IsEmpty() && Health[Index].CurrentHealth > 0.0f)
            {
                const FMassEntityHandle Entity = ChunkContext.GetEntity(Index);
                const FVector Bumper = FMath::ClosestPointOnSegment(MonsterLocation, Sweep->Start, Sweep->End);
                const FVector Offset = MonsterLocation - Bumper;
                const FVector Right = FVector::CrossProduct(FVector::UpVector, Sweep->Direction);
                const bool bLethal = Sweep->Speed >= 430.0f;
                if (TruckCombat->CanRam(Entity, bLethal, WorldTime) && FMath::Abs(Offset.Z) < Definition->CapsuleHalfHeight + 65.0f
                    && FMath::Abs(FVector::DotProduct(Offset, Sweep->Direction)) < Definition->CollisionRadius + 30.0f
                    && FMath::Abs(FVector::DotProduct(Offset, Right)) < Definition->CollisionRadius + 155.0f)
                {
                    FCollisionQueryParams RamParams(SCENE_QUERY_STAT(BBBMonsterTruckRam), false, Sweep->Truck.Get());
                    if (!Actors.IsEmpty())
                    {
                        RamParams.AddIgnoredActor(Actors[Index].Get());
                    }
                    if (!World->LineTraceTestByChannel(Bumper, MonsterLocation, ECC_Visibility, RamParams))
                    {
                        FBBBHitContribution Ram{bLethal ? Definition->MaxHealth * 16.0f : 0.0f, NAME_None, MonsterLocation, Sweep->Direction};
                        Ram.AddDurableDamage = Ram.AddDamage;
                        Ram.AddVelocity = Sweep->Direction * Sweep->Speed + FVector(0.0, 0.0, bLethal ? 125.0 : 0.0);
                        Ram.AddHoldSeconds = bLethal ? 0.0f : 0.1f;
                        Ram.AttackId = Sweep->AttackId;
                        Ram.AttackTime = WorldTime;
                        Ram.SourcePosition = Bumper;
                        Ram.bHasSourcePosition = true;
                        Ram.bWorldSource = true;
                        Ram.bRadial = true;
                        if (Mass->SubmitInput(Entity, FBBBMonsterDamageLocalControlPacket{{Ram}}))
                        {
                            TruckCombat->MarkRammed(Entity, bLethal, WorldTime);
                            continue;
                        }
                    }
                }
            }
            FBBBMonsterCombatFragment& Combat = Combats[Index];
            const auto Specials = ChunkContext.GetFragmentView<FBBBMonsterSpecialFragment>();
            if (!Specials.IsEmpty() && Specials[Index].Fact.HoldsMovement())
            {
                continue;
            }

            if (States[Index].State != EBBBMonsterBehavior::Attack)
            {
                continue;
            }

            // 坡面接缝会让脚短暂离地 留一点时间再判断是否中断动作
            const bool bTrulyAirborne = !Grounds[Index].bGrounded
                && (Grounds[Index].UnsupportedSince < 0.0f || WorldTime - Grounds[Index].UnsupportedSince >= 0.15f);
            if (bTrulyAirborne || Mobility[Index].AttackRatio <= 0.0f
                || Mobility[Index].IsStaggering(WorldTime) || WorldTime < Mobility[Index].HitStopEndsAt)
            {
                Combat.AttackTarget.Reset();
                Combat.bHitAttempted = true;
                Combat.bAttackFinished = true;
                continue;
            }

            const float Elapsed = FMath::Max(WorldTime - States[Index].StateEnteredTime, 0.0f);
            Combat.bAttackFinished = Elapsed >= Combat.AttackWindup + Combat.AttackRecovery;

            // 一次更新可能跨过动画里的接触时刻 这里检查一段时间
            constexpr float SwingActiveWindow = 0.20f;
            const float SwingWindowEnd = FMath::Min(Combat.AttackWindup + SwingActiveWindow, Combat.AttackWindup + Combat.AttackRecovery);
            if (Combat.bHitAttempted || Elapsed < Combat.AttackWindup)
            {
                continue;
            }
            const bool bFinalSwingFrame = Elapsed >= SwingWindowEnd;

            AActor* PlayerPawn = Combat.AttackTarget.Get();
            if (!IsValid(PlayerPawn) || !PlayerPawn->CanBeDamaged())
            {
                Combat.bHitAttempted = true;
                UE_LOG(LogTemp, Verbose, TEXT("[UBBBM]Attack miss AttackId=%u Reason=InvalidTarget"), Combat.AttackId);
                continue;
            }

            auto* Prof = UBBBMonsterFrameSnapshotSubsystem::IsProfilingEnabled()
                ? World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>() : nullptr;

            UPrimitiveComponent* TargetBody = Cast<UPrimitiveComponent>(PlayerPawn->GetRootComponent());
            FVector Contact = PlayerPawn->GetActorLocation();
            if (PlayerPawn == TruckTarget && TargetBody)
            {
                const auto* Box = Cast<UBoxComponent>(TargetBody);
                if (Box)
                {
                    const FTransform& Pose = Box->GetComponentTransform();
                    const FBox Bounds(-Box->GetUnscaledBoxExtent(), Box->GetUnscaledBoxExtent());
                    Contact = Pose.TransformPosition(Bounds.GetClosestPointTo(Pose.InverseTransformPosition(MonsterLocation)));
                }
            }
            else if (TargetBody)
            {
                FVector Closest;
                if (TargetBody->GetClosestPointOnCollision(MonsterLocation, Closest) >= 0.0f)
                {
                    Contact = Closest;
                }
            }

            // 按玩家实际碰撞体最近点校验命中距离（匹配大体型特感与贴身绕圈玩家）
            const float EffectiveHitRange = Combat.AttackRange + 40.0f;
            if (FVector::DistSquared(MonsterLocation, Contact) > FMath::Square(EffectiveHitRange))
            {
                if (bFinalSwingFrame)
                {
                    Combat.bHitAttempted = true;
                    if (Prof)
                    {
                        Prof->RecordAttackEvent(false, false, true, false, false);
                    }
                    UE_LOG(LogTemp, Verbose, TEXT("[UBBBM]Attack miss AttackId=%u Reason=OutOfRange"), Combat.AttackId);
                }
                continue;
            }

            AActor* DamageCauser = Actors.IsEmpty() ? nullptr : const_cast<AActor*>(Actors[Index].Get());
            const FVector ToTarget = (PlayerPawn == TruckTarget ? Contact : PlayerPawn->GetActorLocation()) - MonsterLocation;
            const FVector HorizontalDirection = ToTarget.GetSafeNormal2D();
            const FVector Facing = Transforms[Index].GetTransform().GetRotation().GetForwardVector().GetSafeNormal2D();
            // 放宽挥爪有效扇区至半角 ~81°（Dot >= 0.15）
            if (!HorizontalDirection.IsNearlyZero() && FVector::DotProduct(Facing, HorizontalDirection) < 0.15f)
            {
                if (bFinalSwingFrame)
                {
                    Combat.bHitAttempted = true;
                    if (Prof)
                    {
                        Prof->RecordAttackEvent(false, false, false, true, false);
                    }
                    UE_LOG(LogTemp, Verbose, TEXT("[UBBBM]Attack miss AttackId=%u Reason=OutsideSwing"), Combat.AttackId);
                }
                continue;
            }

            FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBMonsterAttack), false);
            Params.AddIgnoredActor(PlayerPawn);
            if (DamageCauser)
            {
                Params.AddIgnoredActor(DamageCauser);
            }
            // 仅检测场景静态/动态障碍物，禁止用 ECC_Pawn 防止同伴僵尸挡住近战命中
            FCollisionObjectQueryParams ObjectParams;
            ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
            ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
            FHitResult Obstruction;
            if (World->LineTraceSingleByObjectType(Obstruction, MonsterLocation, Contact, ObjectParams, Params))
            {
                if (bFinalSwingFrame)
                {
                    Combat.bHitAttempted = true;
                    if (Prof)
                    {
                        Prof->RecordAttackEvent(false, false, false, false, true);
                    }
                    UE_LOG(LogTemp, Verbose, TEXT("[UBBBM]Attack miss AttackId=%u Reason=Obstructed"), Combat.AttackId);
                }
                continue;
            }
            // 命中成立，立即消耗本轮挥爪判定机会
            Combat.bHitAttempted = true;
            if (Prof)
            {
                Prof->RecordAttackEvent(false, true, false, false, false);
            }
            const FVector Direction = ToTarget.GetSafeNormal();
            FHitResult ContactHit(PlayerPawn, TargetBody, Contact, -Direction);

            // 只向目标贡献本次命中 由目标自身解释生命和物理结果
            const float RequestedDamage = Combat.AttackDamage * Mobility[Index].AttackRatio;
            const auto* Special = Definition ? Definition->Special.Get() : nullptr;
            FBBBHitContribution Hit{RequestedDamage, ContactHit.BoneName, Contact, Direction};
            if (!Networks.IsEmpty())
            {
                Hit.SourceId = Networks[Index].InstanceId;
                Hit.AttackId = FGuid(0, 0, 0, Combat.AttackId);
            }
            if (Special && Special->Kind == EBBBMonsterSpecialKind::Stalker)
            {
                const float Impact = Special->ImpactSpeed;
                const float Lift = Special->ImpactLift;
                float Hold = Special->KnockdownDuration;
                if (!Specials.IsEmpty() && Specials[Index].Fact.Phase == 6)
                {
                    Hold = FMath::Min(Hold * 1.25f, 2.4f);
                }
                Hit.AddVelocity = Direction.GetSafeNormal2D() * Impact + FVector::UpVector * Lift;
                Hit.AddHoldSeconds = Hold;
            }
            BBBHitReceiver::Submit(PlayerPawn, Hit);
        }
    });
}
