#include "BBBMonsterChargeProcessor.h"

#include "MassCommonFragments.h"
#include "Engine/World.h"
#include "MassMovementFragments.h"
#include "MassExecutionContext.h"
#include "MassActorSubsystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpecialDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterSpecialFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterCombatFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehaviorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterTargetFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMobilityFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterGroundFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterTraversalFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Behavior/BBBMonsterBehaviorProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Movement/BBBMonsterLocomotionProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Movement/BBBMonsterNavigation.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterNavigationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassCollisionBody.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Input/LocalControl/Health/FBBBMonsterDamageLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Combat/FBBBHitContribution.h"
#include "BBBWork/UBBBNexus/Combat/BBBHitReceiver.h"

UBBBMonsterChargeProcessor::UBBBMonsterChargeProcessor() : MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    bRequiresGameThreadExecution = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Server | EProcessorExecutionFlags::Standalone);
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Decision;
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterBehaviorProcessor::StaticClass()->GetFName());
    // 行为已经排在伤害之后 冲撞提交的震荡由下一帧解析消费
    ExecutionOrder.ExecuteBefore.Add(BBBMassProcessingGroups::Movement);
}

void UBBBMonsterChargeProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>&)
{
    MonsterQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterSpecialFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterCombatFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterBehaviorFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterHealthFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterTargetFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterMobilityFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterGroundFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterNavigationFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterTraversalFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
}

void UBBBMonsterChargeProcessor::Execute(FMassEntityManager& Manager, FMassExecutionContext& Context)
{
    UWorld* World = Context.GetWorld();
    if (!World || Context.GetDeltaTimeSeconds() <= 0)
    {
        return;
    }
    const float Now = World->GetTimeSeconds();
    const float Delta = FMath::Min(Context.GetDeltaTimeSeconds(), 0.25f);
    struct FBBBChargeFlingRequest
    {
        FMassEntityHandle Charger;
        FMassEntityHandle Target;
        FVector Center = FVector::ZeroVector;
        FVector Direction = FVector::ForwardVector;
        FVector SegmentStart = FVector::ZeroVector;
        float SegmentLength = 0.0f;
        uint32 Serial = 0;
        FGuid SourceId;
    };
    TArray<FBBBChargeFlingRequest, TInlineAllocator<32>> FlingRequests;
    MonsterQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Chunk)
    {
        auto Transforms = Chunk.GetMutableFragmentView<FTransformFragment>();
        auto Speeds = Chunk.GetMutableFragmentView<FMassVelocityFragment>();
        auto Specials = Chunk.GetMutableFragmentView<FBBBMonsterSpecialFragment>();
        auto Combat = Chunk.GetMutableFragmentView<FBBBMonsterCombatFragment>();
        auto Ground = Chunk.GetMutableFragmentView<FBBBMonsterGroundFragment>();
        auto Paths = Chunk.GetMutableFragmentView<FBBBMonsterNavigationFragment>();
        const auto Network = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Targets = Chunk.GetFragmentView<FBBBMonsterTargetFragment>();
        const auto Health = Chunk.GetFragmentView<FBBBMonsterHealthFragment>();
        const auto Injury = Chunk.GetFragmentView<FBBBMonsterMobilityFragment>();
        const auto Traversal = Chunk.GetFragmentView<FBBBMonsterTraversalFragment>();
        const auto Actors = Chunk.GetFragmentView<FMassActorFragment>();
        for (int32 I = 0; I < Specials.Num(); ++I)
        {
            const auto* Definition = Network[I].Definition.Get();
            const auto* Rule = Definition ? Definition->Special.Get() : nullptr;
            if (!Rule || Rule->Kind != EBBBMonsterSpecialKind::Charger)
            {
                continue;
            }
            auto& Special = Specials[I];
            auto& Fact = Special.Fact;
            auto& Transform = Transforms[I].GetMutableTransform();
            const FVector Location = Transform.GetLocation();
            const auto SetPhase = [&](uint8 Phase, float Duration)
            {
                if (Fact.Phase == 2 || Phase == 2)
                {
                    // 进入或离开冲撞时清掉旧路线 让导航按现在的位置重新找路
                    FBBBMonsterNavigation::Reset(Paths[I]);
                    Paths[I].NextPathRefreshTime = Now;
                }
                Fact.Phase = Phase;
                Fact.StartedAt = Now;
                Fact.Duration = Duration;
                Fact.RushDistanceCm = 0;
                UE_LOG(LogTemp, Verbose, TEXT("[BBBCharger] Entity=%d Serial=%u Phase=%u"), Chunk.GetEntity(I).Index, Fact.Serial, Phase);
            };
            if (Health[I].CurrentHealth <= 0 || Injury[I].bCrawling || Injury[I].IsStaggering(Now) || Injury[I].IsShocked(Now)
                || Traversal[I].Fact.Kind != 0 || !Ground[I].bGrounded)
            {
                if (Fact.Phase != 0)
                {
                    SetPhase(0, 0);
                    Special.ReadyAt = Now + Rule->Cooldown;
                    Speeds[I].Value = FVector::ZeroVector;
                }
                continue;
            }
            if (Fact.Phase == 0)
            {
                const auto* Target = Targets[I].TargetActor.Get();
                const float Distance = FVector::Dist2D(Location, Targets[I].TargetLocation);
                if (Now < Special.ReadyAt || !Targets[I].bTargetVisible || !IsValid(Target) || !Target->CanBeDamaged()
                    || Distance < Rule->MinimumRange || Distance > Rule->MaximumRange)
                {
                    continue;
                }
                FVector Direction = (Targets[I].TargetLocation - Location).GetSafeNormal2D();
                FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBChargeReady), false);
                Params.AddIgnoredActor(Target);
                if (!Actors.IsEmpty())
                {
                    Params.AddIgnoredActor(Actors[I].Get());
                }
                FHitResult Wall;
                if (World->SweepSingleByChannel(Wall, Location, Location + Direction * Distance, FQuat::Identity,
                    ECC_WorldStatic, FCollisionShape::MakeCapsule(Definition->CollisionRadius, Definition->CapsuleHalfHeight - 2), Params))
                {
                    continue;
                }
                ++Fact.Serial;
                Fact.Goal = Location + Direction * Rule->RushDistance;
                Special.HitPlayerCount = 0;
                Special.FlungCount = 0;
                for (auto& Player : Special.HitPlayers)
                {
                    Player.Reset();
                }
                Combat[I].AttackTarget.Reset();
                Combat[I].bHitAttempted = true;
                Combat[I].bAttackFinished = true;
                Transform.SetRotation(Direction.ToOrientationQuat());
                Speeds[I].Value = FVector::ZeroVector;
                SetPhase(1, Rule->Windup);
                continue;
            }
            Speeds[I].Value = FVector::ZeroVector;
            if (Fact.Phase == 1 && Now >= Fact.StartedAt + Fact.Duration)
            {
                SetPhase(2, Rule->RushDistance / Rule->RushSpeed);
            }
            if (Fact.Phase == 3 || Fact.Phase == 7)
            {
                if (Now >= Fact.StartedAt + Fact.Duration)
                {
                    SetPhase(0, 0);
                }
                continue;
            }
            if (Fact.Phase != 2)
            {
                continue;
            }
            const FVector Direction = Transform.GetRotation().GetForwardVector().GetSafeNormal2D();
            const float Length = FMath::Min(Rule->RushSpeed * Delta, Rule->RushDistance - Fact.RushDistanceCm);
            FVector End = Location + Direction * FMath::Max(Length, 0.0f);
            FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBChargeMove), false);
            if (!Actors.IsEmpty())
            {
                Params.AddIgnoredActor(Actors[I].Get());
            }
            TArray<APawn*, TInlineAllocator<32>> Players;
            for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It && Players.Num() < 32; ++It)
            {
                APawn* Pawn = It->IsValid() ? It->Get()->GetPawn() : nullptr;
                if (IsValid(Pawn))
                {
                    Players.Add(Pawn);
                    Params.AddIgnoredActor(Pawn);
                }
            }
            bool bStopped = false;
            const auto Shape = FCollisionShape::MakeCapsule(Definition->CollisionRadius, Definition->CapsuleHalfHeight - 2);
            FHitResult Wall;
            if (World->SweepSingleByChannel(Wall, Location, End, FQuat::Identity, ECC_Pawn, Shape, Params))
            {
                End = FMath::Lerp(Location, End, FMath::Max(0.0f, Wall.Time - 0.01f));
                bStopped = true;
            }
            FHitResult Floor;
            const FVector Feet = End - FVector::UpVector * Definition->CapsuleHalfHeight;
            const bool bFloor = World->LineTraceSingleByChannel(Floor, Feet + FVector::UpVector * Definition->MaxStepHeight,
                Feet - FVector::UpVector * (Definition->MaxStepHeight + 10), ECC_WorldStatic, Params);
            if (!bFloor || Floor.ImpactNormal.Z < FMath::Cos(FMath::DegreesToRadians(Definition->MaxWalkableSlopeAngle)))
            {
                End = Location;
                bStopped = true;
            }
            if (bFloor && !bStopped)
            {
                End.Z = Floor.ImpactPoint.Z + Definition->CapsuleHalfHeight;
            }
            for (APawn* Pawn : Players)
            {
                auto* Capsule = Cast<UPrimitiveComponent>(Pawn->GetRootComponent());
                FHitResult Hit;
                if (Capsule && Pawn->CanBeDamaged() && Capsule->SweepComponent(Hit, Location, End, FQuat::Identity, Shape))
                {
                    if (!MakeArrayView(Special.HitPlayers, Special.HitPlayerCount).Contains(Pawn)
                        && Special.HitPlayerCount < 32 && Pawn->CanBeDamaged())
                    {
                        Special.HitPlayers[Special.HitPlayerCount++] = Pawn;
                        FBBBHitContribution Value{Rule->RushDamage, Hit.BoneName, Hit.ImpactPoint, Direction};
                        Value.SourceId = Network[I].InstanceId;
                        Value.AttackId = FGuid(0, 0, 0, Fact.Serial);
                        Value.AddVelocity = Direction * Rule->ImpactSpeed + FVector::UpVector * Rule->ImpactLift;
                        Value.AddHoldSeconds = Rule->KnockdownDuration;
                        BBBHitReceiver::Submit(Pawn, Value);
                    }
                }
            }
            if (auto* Mass = World->GetSubsystem<UBBBMassSubsystem>())
            {
                TArray<FBBBMassCollisionBody> Bodies;
                const FVector Mid = (Location + End) * 0.5f;
                const float Reach = FVector::Dist(Location, End) * 0.5f + Definition->CollisionRadius + 40.0f;
                Mass->OverlapEntities(Mid, Reach, Bodies);
                for (const FBBBMassCollisionBody& Body : Bodies)
                {
                    if (Body.Entity == Chunk.GetEntity(I) || FlingRequests.Num() >= 32)
                    {
                        continue;
                    }
                    FBBBChargeFlingRequest Request;
                    Request.Charger = Chunk.GetEntity(I);
                    Request.Target = Body.Entity;
                    Request.Center = Body.Center;
                    Request.Direction = Direction;
                    Request.SegmentStart = Location;
                    Request.SegmentLength = FVector::Dist2D(Location, End);
                    Request.Serial = Fact.Serial;
                    Request.SourceId = Network[I].InstanceId;
                    FlingRequests.Add(Request);
                }
            }
            Fact.RushDistanceCm += FVector::Dist2D(Location, End);
            Transform.SetLocation(End);
            Ground[I].RequestedDistance = Length;
            Ground[I].MovedDistance = FVector::Dist2D(Location, End);
            if (bFloor && !bStopped)
            {
                Ground[I].SupportNormal = Floor.ImpactNormal;
            }
            Speeds[I].Value = (End - Location) / FMath::Max(Delta, 0.001f);
            if (bStopped || Fact.RushDistanceCm >= Rule->RushDistance - 1 || Now >= Fact.StartedAt + Fact.Duration)
            {
                if (bStopped)
                {
                    for (APawn* Pawn : Players)
                    {
                        if (!Pawn->CanBeDamaged() || Special.HitPlayerCount >= 32
                            || FVector::DistSquared(Pawn->GetActorLocation(), End) > FMath::Square(450.0f)
                            || MakeArrayView(Special.HitPlayers, Special.HitPlayerCount).Contains(Pawn))
                        {
                            continue;
                        }
                        Special.HitPlayers[Special.HitPlayerCount++] = Pawn;
                        const FVector Away = (Pawn->GetActorLocation() - End).GetSafeNormal2D();
                        const FVector Push = Away.IsNearlyZero() ? Direction : Away;
                        FBBBHitContribution Value{Rule->RushDamage * 0.65f, NAME_None, End, Push};
                        Value.SourceId = Network[I].InstanceId;
                        Value.AttackId = FGuid(7, 0, 0, Fact.Serial);
                        Value.AddVelocity = Push * Rule->ImpactSpeed + FVector::UpVector * Rule->ImpactLift;
                        Value.AddHoldSeconds = FMath::Min(Rule->KnockdownDuration, 1.6f);
                        BBBHitReceiver::Submit(Pawn, Value);
                    }
                }
                SetPhase(bStopped ? 7 : 3, Rule->Recovery);
                Special.ReadyAt = Now + Rule->Recovery + Rule->Cooldown;
                Speeds[I].Value = FVector::ZeroVector;
            }
        }
    });
    if (auto* Mass = World->GetSubsystem<UBBBMassSubsystem>())
    {
        for (const FBBBChargeFlingRequest& Request : FlingRequests)
        {
            if (!Manager.IsEntityValid(Request.Charger) || !Manager.IsEntityValid(Request.Target))
            {
                continue;
            }
            auto* Special = Manager.GetFragmentDataPtr<FBBBMonsterSpecialFragment>(Request.Charger);
            auto* TargetNetwork = Manager.GetFragmentDataPtr<FBBBMonsterNetworkFragment>(Request.Target);
            auto* TargetHealth = Manager.GetFragmentDataPtr<FBBBMonsterHealthFragment>(Request.Target);
            auto* TargetTransform = Manager.GetFragmentDataPtr<FTransformFragment>(Request.Target);
            const auto* TargetDefinition = TargetNetwork ? TargetNetwork->Definition.Get() : nullptr;
            const auto* TargetRule = TargetDefinition ? TargetDefinition->Special.Get() : nullptr;
            if (!Special || !TargetHealth || !TargetTransform || !TargetDefinition || TargetHealth->CurrentHealth <= 0.0f
                || (TargetRule && TargetRule->Kind != EBBBMonsterSpecialKind::None) || Special->FlungCount >= 16)
            {
                continue;
            }
            bool bAlready = false;
            for (uint8 FlungIndex = 0; FlungIndex < Special->FlungCount; ++FlungIndex)
            {
                if (Special->FlungZombies[FlungIndex] == Request.Target)
                {
                    bAlready = true;
                    break;
                }
            }
            if (bAlready)
            {
                continue;
            }
            const FVector Right = FVector::CrossProduct(FVector::UpVector, Request.Direction).GetSafeNormal();
            const float Along = FVector::DotProduct(Request.Center - Request.SegmentStart, Request.Direction);
            if (Along < -40.0f || Along > Request.SegmentLength + 80.0f || Right.IsNearlyZero())
            {
                continue;
            }
            const float Side = FVector::DotProduct(Request.Center - Request.SegmentStart, Right);
            const FVector FlungDirection = Right * (Side >= 0.0f ? 1.0f : -1.0f);
            float SafeLateralDistance = 220.0f;
            FHitResult WallHit;
            const FVector TraceStart = TargetTransform->GetTransform().GetLocation() + FVector::UpVector * 30.0f;
            const FVector TraceEnd = TraceStart + FlungDirection * (SafeLateralDistance + TargetDefinition->CollisionRadius + 10.0f);
            if (World->LineTraceSingleByChannel(WallHit, TraceStart, TraceEnd, ECC_WorldStatic))
            {
                SafeLateralDistance = FMath::Max(0.0f, WallHit.Distance - TargetDefinition->CollisionRadius - 10.0f);
            }
            TargetTransform->GetMutableTransform().AddToTranslation(FlungDirection * SafeLateralDistance + FVector::UpVector * 40.0f);
            if (auto* Ground = Manager.GetFragmentDataPtr<FBBBMonsterGroundFragment>(Request.Target))
            {
                Ground->bGrounded = false;
            }
            if (auto* Speed = Manager.GetFragmentDataPtr<FMassVelocityFragment>(Request.Target))
            {
                Speed->Value = FlungDirection * 780.0f + FVector::UpVector * 160.0f;
            }
            if (auto* Path = Manager.GetFragmentDataPtr<FBBBMonsterNavigationFragment>(Request.Target))
            {
                FBBBMonsterNavigation::Reset(*Path);
            }
            FBBBHitContribution Hit;
            Hit.AddVelocity = FlungDirection * 780.0f + FVector::UpVector * 160.0f;
            Hit.MonsterShockSeconds = 0.55f;
            Hit.bWorldSource = true;
            Hit.AttackId = FGuid(Request.Serial, 0, 0, Special->FlungCount + 1);
            Hit.SourceId = Request.SourceId;
            Hit.AttackTime = Now;
            Hit.Part = static_cast<uint8>(EBBBMonsterHitRegion::Torso);
            Hit.Position = Request.Center;
            Hit.Direction = FlungDirection;
            Hit.Normal = FVector::UpVector;
            Hit.PlayerId = INDEX_NONE;
            FBBBMonsterDamageLocalControlPacket Packet;
            Packet.Hits.Add(Hit);
            if (Packet.IsValid())
            {
                Mass->SubmitInput(Request.Target, MoveTemp(Packet));
            }
            Special->FlungZombies[Special->FlungCount++] = Request.Target;
        }
    }
}
