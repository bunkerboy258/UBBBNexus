#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Perception/BBBMonsterPerceptionProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Combat/BBBMonsterTruckCombatSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterPerceptionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterTargetFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterStimulusFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterDamageFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterNavigationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMobilityFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Health/BBBMonsterDamageProcessor.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Projectile/BBBThrowable.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Projectile/Config/BBBThrowableDefinition.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Components/PrimitiveComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include <atomic>
#include "HAL/CriticalSection.h"
#include "MassActorSubsystem.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "HAL/IConsoleManager.h"

namespace
{
    TAutoConsoleVariable<float> MonsterPerceptionDormantDistance(TEXT("bbb.Monster.Perception.DormantDistance"), 7500.0f,
        TEXT("无目标且无声源线索时进入远距低频感知的距离阈值(cm)，<=0 关闭"), ECVF_Default);
}

UBBBMonsterPerceptionProcessor::UBBBMonsterPerceptionProcessor()
    : MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Decision;
    bRequiresGameThreadExecution = true;
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterDamageProcessor::StaticClass()->GetFName());
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Server | EProcessorExecutionFlags::Standalone);
}

void UBBBMonsterPerceptionProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    MonsterQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterPerceptionFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterTargetFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterHealthFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterDamageFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterNavigationFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterMobilityFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddRequirement<FBBBMonsterStimulusFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
}

void UBBBMonsterPerceptionProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    UWorld* World = Context.GetWorld();
    FBBBMonsterProfileScope ProfileScope(World, EBBBMonsterProfileSlot::Perception);
    if (!ensureMsgf(World != nullptr, TEXT("[UBBBM]Monster perception requires a valid world")))
    {
        return;
    }
    if (World->GetNetMode() == NM_Client)
    {
        return;
    }
    const float Now = World->GetTimeSeconds();
    const float FrameDelta = Context.GetDeltaTimeSeconds();
    const auto* GameState = World->GetGameState();
    const double ServerTime = GameState ? GameState->GetServerWorldTimeSeconds() : Now;

    // 在游戏线程先取好玩家的位置等信息 后面各块共用同一份数据
    struct FPlayerSnapshot
    {
        APawn* Pawn = nullptr;
        const AActor* MovingBaseActor = nullptr;
        int32 PlayerId = INDEX_NONE;
        FVector Location = FVector::ZeroVector;
        FVector Center = FVector::ZeroVector;
        float HalfHeight = 80.0f;
        float Speed2D = 0.0f;
    };
    TArray<FPlayerSnapshot, TInlineAllocator<16>> Players;
    TMap<int32, int32> PlayerIndexById;
    TMap<const AActor*, int32> PlayerIndexByActor;
    for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
    {
        if (It->IsValid() && IsValid(It->Get()->GetPawn()) && It->Get()->GetPawn()->CanBeDamaged())
        {
            APawn* Pawn = It->Get()->GetPawn();
            FPlayerSnapshot Snap;
            Snap.Pawn = Pawn;
            Snap.Location = Pawn->GetActorLocation();
            Snap.Center = Snap.Location;
            Snap.HalfHeight = 80.0f;
            if (const auto* Body = Cast<UPrimitiveComponent>(Pawn->GetRootComponent()))
            {
                Snap.Center = Body->Bounds.Origin;
                Snap.HalfHeight = FMath::Clamp(static_cast<float>(Body->Bounds.BoxExtent.Z), 20.0f, 100.0f);
            }
            Snap.Speed2D = static_cast<float>(Pawn->GetVelocity().Size2D());
            if (const auto* Base = Pawn->GetMovementBase(); Base && Base->Mobility == EComponentMobility::Movable)
            {
                Snap.MovingBaseActor = Base->GetOwner();
                Snap.Speed2D = static_cast<float>((Pawn->GetVelocity() + Base->GetComponentVelocity()).Size2D());
            }
            if (const auto* PlayerState = It->Get()->GetPlayerState<APlayerState>(); PlayerState && PlayerState->GetPlayerId() >= 0)
            {
                Snap.PlayerId = PlayerState->GetPlayerId();
            }
            const int32 SnapIndex = Players.Add(Snap);
            PlayerIndexByActor.Add(Pawn, SnapIndex);
            if (Snap.PlayerId >= 0)
            {
                PlayerIndexById.Add(Snap.PlayerId, SnapIndex);
            }
        }
    }
    const int32 EntityCount = MonsterQuery.GetNumMatchingEntities();
    if (EntityCount == 0)
    {
        return;
    }

    // 烟雾区按时间刷新 避免每次检查视野都重新遍历场景
    if (NextSmokeRefreshTime < 0.0 || Now >= NextSmokeRefreshTime || Now < NextSmokeRefreshTime - 0.5)
    {
        NextSmokeRefreshTime = Now + 0.25;
        CachedSmokeAreas.Reset();
        for (TActorIterator<ABBBThrowable> It(World); It; ++It)
        {
            const auto* Definition = It->GetDefinition();
            const auto& Fact = It->RuntimeData.Explosion.ReadExplosionState().Fact;
            if (!Definition || !Fact.bHasArea)
            {
                continue;
            }
            const auto& Area = Definition->Explosion.Area;
            if (Area.bObscuresSight && ServerTime >= Fact.Time + 0.6 && ServerTime < Fact.Time + Area.Duration - 0.8)
            {
                CachedSmokeAreas.Emplace(Fact.AreaGround, FVector2D(Area.RadiusAtAge(ServerTime - Fact.Time), Area.Height));
            }
        }
    }

    const auto& SmokeAreas = CachedSmokeAreas;
    const auto& ReadPlayers = Players;
    const auto& ReadPlayerIndexById = PlayerIndexById;
    const auto& ReadPlayerIndexByActor = PlayerIndexByActor;
    std::atomic<int32> TraceBudget{96};
    FCriticalSection AlertLock;
    TArray<TPair<FMassEntityHandle, FVector>> Alerts;
    TArray<FVector> AlertOrigins;
    TArray<float> AlertRanges;
    const bool bMultiPlayerStagger = ReadPlayers.Num() > 2;
    const auto* TruckCombat = World->GetSubsystem<UBBBMonsterTruckCombatSubsystem>();
    AActor* Truck = TruckCombat ? TruckCombat->GetAttackTarget() : nullptr;
    const auto* TruckBox = Truck ? Cast<UBoxComponent>(Truck->GetRootComponent()) : nullptr;
    const FTransform TruckPose = TruckBox ? TruckBox->GetComponentTransform() : FTransform::Identity;
    const FVector TruckExtent = TruckBox ? TruckBox->GetUnscaledBoxExtent() : FVector::ZeroVector;

    const auto IsBlockedBySmoke = [&SmokeAreas](const FVector& Eye, const FVector& Sample)
    {
        return SmokeAreas.ContainsByPredicate([&](const TPair<FVector, FVector2D>& Area)
        {
            const FVector Ray = Sample - Eye;
            const FVector Start = Eye - Area.Key;
            double Begin = 0.0;
            double End = 1.0;
            if (FMath::IsNearlyZero(Ray.Z))
            {
                if (Start.Z < 0.0 || Start.Z > Area.Value.Y)
                {
                    return false;
                }
            }
            else
            {
                const double Bottom = -Start.Z / Ray.Z;
                const double Top = (Area.Value.Y - Start.Z) / Ray.Z;
                Begin = FMath::Max(Begin, FMath::Min(Bottom, Top));
                End = FMath::Min(End, FMath::Max(Bottom, Top));
                if (Begin > End)
                {
                    return false;
                }
            }
            const double Closest = FMath::Clamp(-(Start.X * Ray.X + Start.Y * Ray.Y)
                / FMath::Max(Ray.SizeSquared2D(), UE_SMALL_NUMBER), Begin, End);
            return (Start + Closest * Ray).SizeSquared2D() <= FMath::Square(Area.Value.X);
        });
    };

    const float DormantDist = MonsterPerceptionDormantDistance.GetValueOnGameThread();
    const float DormantDistSq = DormantDist > 0.0f ? FMath::Square(DormantDist) : 0.0f;

    // 分块检查视野 玩家数据读上面的快照 场景遮挡还需要查询物理世界
    MonsterQuery.ParallelForEachEntityChunk(Context,
        [&ReadPlayers, &ReadPlayerIndexById, &ReadPlayerIndexByActor, &Alerts, &AlertOrigins, &AlertRanges,
            &AlertLock, &TraceBudget, &IsBlockedBySmoke, bMultiPlayerStagger, World, Now, ServerTime, FrameDelta, DormantDistSq,
            Truck, TruckPose, TruckExtent](FMassExecutionContext& Chunk)
    {
        const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
        auto Perceptions = Chunk.GetMutableFragmentView<FBBBMonsterPerceptionFragment>();
        auto Targets = Chunk.GetMutableFragmentView<FBBBMonsterTargetFragment>();
        const auto Networks = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Health = Chunk.GetFragmentView<FBBBMonsterHealthFragment>();
        const auto Damage = Chunk.GetFragmentView<FBBBMonsterDamageFragment>();
        const auto Navigation = Chunk.GetFragmentView<FBBBMonsterNavigationFragment>();
        const auto Mobility = Chunk.GetFragmentView<FBBBMonsterMobilityFragment>();
        const auto Stimuli = Chunk.GetFragmentView<FBBBMonsterStimulusFragment>();
        const auto Actors = Chunk.GetFragmentView<FMassActorFragment>();
        TArray<TPair<FMassEntityHandle, FVector>, TInlineAllocator<8>> LocalAlerts;
        TArray<FVector, TInlineAllocator<8>> LocalAlertOrigins;
        TArray<float, TInlineAllocator<8>> LocalAlertRanges;

        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            auto& Sense = Perceptions[Index];
            auto& Target = Targets[Index];
            const auto* Settings = Networks[Index].Definition.Get();
            if (!Settings)
            {
                continue;
            }
            const bool bRetaliationOnly = Settings->TargetAcquisitionMode == EBBBMonsterTargetAcquisitionMode::RetaliationOnly;
            const auto ClearTarget = [&Target, &Sense, bRetaliationOnly, Now]()
            {
                if (Target.bHasTarget)
                {
                    ++Target.Revision;
                    if (bRetaliationOnly)
                    {
                        Sense.InvestigationFinishedAt = Now;
                    }
                }
                Target.bHasTarget = false;
                Target.bTargetVisible = false;
                Target.bIsInitialTarget = false;
                Target.TargetActor.Reset();
            };
            const AActor* TargetActor = Target.TargetActor.Get();
            const bool bTargetValidInPlayers = TargetActor != nullptr
                && (ReadPlayerIndexByActor.Contains(TargetActor) || TargetActor == Truck);
            bool bRetargetHordePlayer = false;
            if (Target.TargetActor.IsStale() || (TargetActor && !bTargetValidInPlayers))
            {
                bRetargetHordePlayer = Target.bIsInitialTarget;
                ClearTarget();
                TargetActor = nullptr;
            }
            const bool bShocked = !Mobility.IsEmpty() && Mobility[Index].IsShocked(Now);
            if (Health[Index].CurrentHealth <= 0.0f || bShocked)
            {
                ClearTarget();
                Sense.Contacts.Reset();
                if (bShocked)
                {
                    Sense.InvestigationFinishedAt = Now;
                    Sense.LastSenseTime = Now;
                }
                continue;
            }
            const FVector Location = Transforms[Index].GetTransform().GetLocation();
            const auto& Path = Navigation[Index];
            if (!bRetaliationOnly && !Target.bIsInitialTarget && Target.bHasTarget && !Target.bTargetVisible &&
                Path.TargetRevision == Target.Revision && Path.bReachedDestination)
            {
                Sense.InvestigationFinishedAt = Now;
                for (auto& Contact : Sense.Contacts)
                {
                    Contact.bConfirmed = false;
                    Contact.Awareness = 0.0f;
                }
                ClearTarget();
                TargetActor = nullptr;
            }
            if (Now < Sense.NextSenseTime)
            {
                continue;
            }
            const float Delta = FMath::Max(0.0f, Sense.LastSenseTime < 0.0f ? FrameDelta : Now - Sense.LastSenseTime);
            Sense.LastSenseTime = Now;

            // 近处更频繁地检查视野 远处两次检查之间继续使用已有目标
            float ClosestPlayerDistSq = FLT_MAX;
            for (const auto& P : ReadPlayers)
            {
                ClosestPlayerDistSq = FMath::Min(ClosestPlayerDistSq, static_cast<float>(FVector::DistSquared(Location, P.Location)));
            }
            const bool bDormantFar = !ReadPlayers.IsEmpty() && DormantDistSq > 0.0f
                && ClosestPlayerDistSq > DormantDistSq && !Target.bHasTarget && Stimuli[Index].EndsAt < Now;
            const float BaseSenseInterval = ReadPlayers.IsEmpty() ? 0.1f
                : bDormantFar ? (0.85f + static_cast<float>(static_cast<uint32>(Chunk.GetEntity(Index).Index) % 7u) * 0.04f)
                : ClosestPlayerDistSq > FMath::Square(2500.0f) ? 0.35f
                : ClosestPlayerDistSq > FMath::Square(1200.0f) ? 0.20f : 0.10f;
            Sense.NextSenseTime = Now + BaseSenseInterval;

            const FBBBMonsterDamageTotals* Latest = nullptr;
            for (const auto& Pair : Damage[Index].Contributions)
            {
                if (Pair.Value.Parts.Sum() > 0.0 && (!Latest || Pair.Value.LastHitTime > Latest->LastHitTime))
                {
                    Latest = &Pair.Value;
                }
            }
            const FBBBMonsterDamageTotals* RecentDamage = nullptr;
            float DamageEvidenceTime = -FLT_MAX;
            if (Latest && Latest->LastHitTime > Sense.LastDamageTime)
            {
                Sense.LastDamageTime = Latest->LastHitTime;
                const double Age = ServerTime - Latest->LastHitTime;
                if (Age >= -0.1 && Age < Settings->TargetMemoryDuration)
                {
                    RecentDamage = Latest;
                    DamageEvidenceTime = Now - static_cast<float>(FMath::Max(Age, 0.0));
                }
            }
            if (bDormantFar && !RecentDamage && Sense.InitialTargetPlayerId == INDEX_NONE && !bRetargetHordePlayer && Sense.Contacts.IsEmpty())
            {
                continue;
            }
            const bool bDamageEvidence = RecentDamage && RecentDamage->bHasSourcePosition;
            FVector EvidencePosition = bDamageEvidence ? RecentDamage->LastSourcePosition : FVector::ZeroVector;
            float EvidenceTime = bDamageEvidence ? DamageEvidenceTime : -FLT_MAX;

            const int32 InitialTargetPlayerId = Sense.InitialTargetPlayerId;
            Sense.InitialTargetPlayerId = INDEX_NONE;
            if (!Target.bHasTarget && (InitialTargetPlayerId != INDEX_NONE || bRetargetHordePlayer))
            {
                // 出生时已经警觉的个体还要看配置是否允许主动寻找目标
                const int32* AssignedIdx = InitialTargetPlayerId != INDEX_NONE
                    ? ReadPlayerIndexById.Find(InitialTargetPlayerId) : nullptr;
                int32 PickedIdx = AssignedIdx ? *AssignedIdx : INDEX_NONE;
                if (PickedIdx == INDEX_NONE && !ReadPlayers.IsEmpty())
                {
                    float NearestSq = FLT_MAX;
                    for (int32 PlayerIdx = 0; PlayerIdx < ReadPlayers.Num(); ++PlayerIdx)
                    {
                        const float DistSq = static_cast<float>(FVector::DistSquared(Location, ReadPlayers[PlayerIdx].Location));
                        if (DistSq < NearestSq)
                        {
                            NearestSq = DistSq;
                            PickedIdx = PlayerIdx;
                        }
                    }
                }
                if (PickedIdx != INDEX_NONE)
                {
                    APawn* AssignedPawn = ReadPlayers[PickedIdx].Pawn;
                    const FVector AssignedLoc = ReadPlayers[PickedIdx].Location;
                    ++Target.Revision;
                    Target.TargetActor = AssignedPawn;
                    Target.TargetLocation = AssignedLoc;
                    Target.LastSeenTime = Now;
                    Target.EvidenceTime = Now;
                    Target.bHasTarget = true;
                    Target.bTargetVisible = false;
                    Target.bIsInitialTarget = true;
                    TargetActor = AssignedPawn;

                    Sense.Contacts.Reset();
                    auto& Contact = Sense.Contacts.AddDefaulted_GetRef();
                    Contact.Actor = AssignedPawn;
                    Contact.Position = AssignedLoc;
                    Contact.ConfirmedAt = Now;
                    Contact.bConfirmed = true;
                }
            }
            else if (bRetaliationOnly && !Target.bHasTarget && RecentDamage)
            {
                const int32* AssignedIdx = ReadPlayerIndexById.Find(RecentDamage->PlayerId);
                APawn* AssignedPawn = AssignedIdx ? ReadPlayers[*AssignedIdx].Pawn : nullptr;
                if (AssignedPawn && !bDamageEvidence)
                {
                    EvidencePosition = ReadPlayers[*AssignedIdx].Location;
                    EvidenceTime = DamageEvidenceTime;
                }

                if (AssignedPawn && EvidenceTime > Sense.InvestigationFinishedAt &&
                    FVector::DistSquared(Location, EvidencePosition) <= FMath::Square(Settings->TargetLeashDistance))
                {
                    ++Target.Revision;
                    Target.TargetActor = AssignedPawn;
                    Target.TargetLocation = EvidencePosition;
                    Target.LastSeenTime = EvidenceTime;
                    Target.EvidenceTime = EvidenceTime;
                    Target.bHasTarget = true;
                    Target.bTargetVisible = false;
                    Target.bIsInitialTarget = false;
                    TargetActor = AssignedPawn;

                    Sense.Contacts.Reset();
                    auto& Contact = Sense.Contacts.AddDefaulted_GetRef();
                    Contact.Actor = AssignedPawn;
                    Contact.Position = EvidencePosition;
                    Contact.ConfirmedAt = EvidenceTime;
                    Contact.bConfirmed = true;
                }
            }

            // 看见目标前继续更新初始目标点 避免小怪还在赶路时就丢掉线索
            if (Target.bHasTarget && Target.bIsInitialTarget && TargetActor)
            {
                if (const int32* LockedIdx = ReadPlayerIndexByActor.Find(TargetActor))
                {
                    const FVector LockedLoc = ReadPlayers[*LockedIdx].Location;
                    auto* LockedContact = Sense.Contacts.FindByPredicate([TargetActor](const auto& Contact)
                    {
                        return Contact.Actor == TargetActor;
                    });
                    if (!LockedContact)
                    {
                        LockedContact = &Sense.Contacts.AddDefaulted_GetRef();
                        LockedContact->Actor = ReadPlayers[*LockedIdx].Pawn;
                    }
                    LockedContact->Position = LockedLoc;
                    LockedContact->ConfirmedAt = Now;
                    LockedContact->bConfirmed = true;
                }
            }

            Sense.Contacts.RemoveAll([&ReadPlayerIndexByActor, TargetActor, bRetaliationOnly](const auto& Contact)
            {
                const AActor* ContactActor = Contact.Actor.Get();
                return !ContactActor || !ReadPlayerIndexByActor.Contains(ContactActor)
                    || (bRetaliationOnly && ContactActor != TargetActor);
            });

            const FVector Eye = Location + FVector::UpVector * (Settings->CapsuleHalfHeight * 0.65f);
            const FVector Facing = Transforms[Index].GetTransform().GetRotation().GetForwardVector().GetSafeNormal2D();
            const float HalfSightCos = FMath::Cos(FMath::DegreesToRadians(Settings->SightAngle * 0.5f));
            const AActor* SelfActor = !Actors.IsEmpty() ? Actors[Index].Get() : nullptr;

            // 记住当前看得见的目标有多远 后面用它比较其他玩家
            float CurrentTargetDist = FLT_MAX;
            const bool bHasVisibleLockedTarget = Target.bHasTarget && Target.bTargetVisible && TargetActor != nullptr;
            if (bHasVisibleLockedTarget)
            {
                if (const int32* CurIdx = ReadPlayerIndexByActor.Find(TargetActor))
                {
                    CurrentTargetDist = FVector::Distance(Location, ReadPlayers[*CurIdx].Location);
                }
            }
            const bool bScanOtherPlayers = !bMultiPlayerStagger || !bHasVisibleLockedTarget || Now >= Sense.NextOtherPlayerScanTime;
            if (bMultiPlayerStagger && bHasVisibleLockedTarget && bScanOtherPlayers)
            {
                Sense.NextOtherPlayerScanTime = Now + 0.4f;
            }

            for (const auto& PlayerSnap : ReadPlayers)
            {
                APawn* Player = PlayerSnap.Pawn;
                if (bRetaliationOnly && TargetActor != Player)
                {
                    continue;
                }
                const bool bIsCurrentTarget = (TargetActor == Player);
                if (!bIsCurrentTarget && !bScanOtherPlayers)
                {
                    continue;
                }

                const float Distance = FVector::Distance(Location, PlayerSnap.Location);
                // 其他玩家没有近到值得切换目标时 就不再为他做遮挡查询
                if (bMultiPlayerStagger && bHasVisibleLockedTarget && !bIsCurrentTarget)
                {
                    const bool bCanBeat = Distance <= CurrentTargetDist * Settings->TargetSwitchRatio
                        && (CurrentTargetDist - Distance) >= Settings->TargetSwitchAdvantage;
                    if (!bCanBeat)
                    {
                        continue;
                    }
                }

                auto* Found = Sense.Contacts.FindByPredicate([Player](const auto& Contact)
                {
                    return Contact.Actor == Player;
                });
                if (!Found)
                {
                    if (Distance > Sense.SightRange)
                    {
                        continue;
                    }
                    FBBBMonsterVisualContact Contact;
                    Contact.Actor = Player;
                    Sense.Contacts.Add(Contact);
                    Found = &Sense.Contacts.Last();
                }
                auto& Contact = *Found;
                const bool bContinuous = Contact.bVisible && Delta <= FMath::Max(0.5f, Settings->SightConfirmMax);
                Contact.bVisible = false;
                const FVector Direction = (PlayerSnap.Location - Location).GetSafeNormal2D();
                int32 VisibleSamples = 0;
                if (Distance <= Sense.SightRange && FVector::DotProduct(Facing, Direction) >= HalfSightCos)
                {
                    FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBMonsterVision), false);
                    Params.AddIgnoredActor(Player);
                    if (PlayerSnap.MovingBaseActor)
                    {
                        Params.AddIgnoredActor(PlayerSnap.MovingBaseActor);
                    }
                    if (SelfActor)
                    {
                        Params.AddIgnoredActor(SelfActor);
                    }
                    if (Contact.bConfirmed)
                    {
                        // 先看身体中间 能看到就不用继续查头和腿
                        for (float Height : {0.0f, 0.65f, -0.5f})
                        {
                            if (TraceBudget.fetch_sub(1, std::memory_order_relaxed) <= 0)
                            {
                                break;
                            }
                            const FVector Sample = PlayerSnap.Center + FVector::UpVector * PlayerSnap.HalfHeight * Height;
                            if (IsBlockedBySmoke(Eye, Sample))
                            {
                                continue;
                            }
                            FHitResult Blocker;
                            if (!World->LineTraceSingleByChannel(Blocker, Eye, Sample, ECC_Visibility, Params))
                            {
                                VisibleSamples = 3;
                                break;
                            }
                        }
                    }
                    else
                    {
                        for (float Height : {0.65f, 0.0f, -0.5f})
                        {
                            if (TraceBudget.fetch_sub(1, std::memory_order_relaxed) <= 0)
                            {
                                break;
                            }
                            const FVector Sample = PlayerSnap.Center + FVector::UpVector * PlayerSnap.HalfHeight * Height;
                            if (IsBlockedBySmoke(Eye, Sample))
                            {
                                continue;
                            }
                            FHitResult Blocker;
                            if (!World->LineTraceSingleByChannel(Blocker, Eye, Sample, ECC_Visibility, Params))
                            {
                                ++VisibleSamples;
                            }
                        }
                    }
                }
                Contact.bVisible = VisibleSamples > 0;
                if (Contact.bVisible)
                {
                    const float Exposure = VisibleSamples / 3.0f;
                    const float Motion = FMath::Clamp(PlayerSnap.Speed2D / 600.0f, 0.0f, 1.0f);
                    const float Difficulty = FMath::Clamp(Distance / FMath::Max(Sense.SightRange, 1.0f) + (1.0f - Exposure) * 0.35f - Motion * 0.2f, 0.0f, 1.0f);
                    const float ConfirmDuration = FMath::Lerp(Settings->SightConfirmMin, Settings->SightConfirmMax, Difficulty);
                    /** 连续采样使用真实间隔 长时间未观察不能凭最后一帧补算可见历史 */
                    const float VisibleDelta = bContinuous ? Delta : FMath::Min(FrameDelta, 0.1f);
                    if (!Contact.bConfirmed && Delta > FMath::Max(0.5f, Settings->SightConfirmMax))
                    {
                        Contact.Awareness = 0.0f;
                    }
                    Contact.Awareness = FMath::Min(1.0f, Contact.Awareness + FMath::Max(VisibleDelta, 0.0f) / ConfirmDuration);
                    Contact.bConfirmed = Contact.bConfirmed || Contact.Awareness >= 1.0f;
                    if (Contact.bConfirmed)
                    {
                        Contact.Position = PlayerSnap.Location;
                        Contact.ConfirmedAt = Now;
                    }
                }
                if (!Contact.bVisible)
                {
                    Contact.Awareness = FMath::Max(0.0f, Contact.Awareness - FMath::Max(Delta, 0.0f) / Settings->AwarenessDecayDuration);
                    const bool bInitialLocked = Target.bIsInitialTarget && Contact.Actor == TargetActor;
                    if (!bInitialLocked && Now - Contact.ConfirmedAt >= Settings->TargetMemoryDuration)
                    {
                        Contact.bConfirmed = false;
                    }
                }
                if (Path.ExcludedUntil > Now && FVector::DistSquared(Path.ExcludedPosition, Contact.Position) < FMath::Square(200.0f))
                {
                    Contact.ExcludedUntil = Path.ExcludedUntil;
                    Contact.ExcludedPosition = Path.ExcludedPosition;
                }
            }
            FBBBMonsterVisualContact* Best = nullptr;
            FBBBMonsterVisualContact* Current = nullptr;
            float BestDistance = FLT_MAX;
            for (auto& Contact : Sense.Contacts)
            {
                if (!Contact.bConfirmed || !Contact.Actor.IsValid())
                {
                    continue;
                }
                if (Now < Contact.ExcludedUntil && FVector::DistSquared(Contact.Position, Contact.ExcludedPosition) < FMath::Square(200.0f))
                {
                    continue;
                }
                const float Distance = FVector::Distance(Location, Contact.Position);
                const bool bInitialLocked = Target.bIsInitialTarget && Contact.Actor == Target.TargetActor;
                if (!bInitialLocked && Distance > Settings->TargetLeashDistance)
                {
                    continue;
                }
                if (Contact.Actor == Target.TargetActor)
                {
                    Current = &Contact;
                }
                if (Contact.bVisible && Distance < BestDistance)
                {
                    Best = &Contact;
                    BestDistance = Distance;
                }
            }
            auto* Selected = Current;
            if (!Current)
            {
                Selected = Best;
                Sense.SwitchCandidate.Reset();
            }
            if (Current && Best && Best != Current)
            {
                const float CurrentDistance = FVector::Distance(Location, Current->Position);
                const bool bBetter = BestDistance <= CurrentDistance * Settings->TargetSwitchRatio &&
                    CurrentDistance - BestDistance >= Settings->TargetSwitchAdvantage;
                if (bBetter)
                {
                    if (Sense.SwitchCandidate != Best->Actor)
                    {
                        Sense.SwitchCandidate = Best->Actor;
                        Sense.SwitchStartedAt = Now;
                    }
                    if (Now - Sense.SwitchStartedAt >= Settings->TargetSwitchDuration)
                    {
                        Selected = Best;
                        Sense.SwitchCandidate.Reset();
                    }
                }
                if (!bBetter)
                {
                    Sense.SwitchCandidate.Reset();
                }
            }
            if (!Best || Best == Current)
            {
                Sense.SwitchCandidate.Reset();
            }

            if (!Selected && !bDamageEvidence && Truck && !TruckExtent.IsNearlyZero() && !Settings->Special && !bRetaliationOnly
                && FVector::DistSquared2D(TruckPose.GetLocation(), Location) < FMath::Square(1800.0))
            {
                FVector Surface = TruckPose.TransformPosition(
                    FBox(-TruckExtent, TruckExtent).GetClosestPointTo(TruckPose.InverseTransformPosition(Location)));
                const double TruckDistance = FVector::Dist(Surface, Location);
                const bool bExcluded = Path.ExcludedUntil > Now
                    && FVector::DistSquared2D(Path.ExcludedPosition, Surface) < FMath::Square(200.0);
                const bool bRetainSight = Target.TargetActor == Truck && Target.bTargetVisible
                    && Now - Target.LastSeenTime < 0.35f;
                FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBMonsterTruckVision), false, Truck);
                if (!Actors.IsEmpty())
                {
                    Params.AddIgnoredActor(Actors[Index].Get());
                }
                if (!bExcluded && TruckDistance <= 1250.0
                    && (bRetainSight || (TraceBudget.fetch_sub(1, std::memory_order_relaxed) > 0
                        && !World->LineTraceTestByChannel(Eye, Surface, ECC_Visibility, Params))))
                {
                    if (Target.TargetActor != Truck || !Target.bHasTarget)
                    {
                        ++Target.Revision;
                    }
                    Surface.Z = Location.Z;
                    Target.TargetActor = Truck;
                    Target.TargetLocation = Surface;
                    if (!bRetainSight)
                    {
                        Target.LastSeenTime = Now;
                    }
                    Target.EvidenceTime = Now;
                    Target.bHasTarget = true;
                    Target.bTargetVisible = true;
                    Target.bIsInitialTarget = false;
                    continue;
                }
            }

            if (bRetaliationOnly && Target.bHasTarget && (!Selected || !Selected->bVisible) &&
                Path.TargetRevision == Target.Revision && Path.bReachedDestination)
            {
                Sense.Contacts.Reset();
                ClearTarget();
                continue;
            }

            if (!bRetaliationOnly && !Selected && Stimuli[Index].Time <= Now && Now < Stimuli[Index].EndsAt &&
                Stimuli[Index].Time > Sense.InvestigationFinishedAt && Stimuli[Index].Time > Target.EvidenceTime &&
                Stimuli[Index].Time > EvidenceTime && (Target.bHasTarget || Sense.PassiveInvestigationRange <= 0.0f
                    || FVector::DistSquared(Stimuli[Index].Position, Location) <= FMath::Square(Sense.PassiveInvestigationRange)))
            {
                EvidencePosition = Stimuli[Index].Position;
                EvidenceTime = Stimuli[Index].Time;
            }
            if (Selected && (bRetaliationOnly || !bDamageEvidence || Selected->bVisible))
            {
                if (Target.TargetActor != Selected->Actor || !Target.bHasTarget)
                {
                    ++Target.Revision;
                }
                Target.TargetLocation = Selected->Position;
                Target.LastSeenTime = Selected->ConfirmedAt;
                Target.EvidenceTime = Selected->ConfirmedAt;
                Target.bHasTarget = true;
                Target.bTargetVisible = Selected->bVisible;
                Target.TargetActor = Selected->Actor;
                if (Selected->bVisible)
                {
                    Target.bIsInitialTarget = false;
                }
                if (Selected->bVisible && Now >= Sense.NextAllyAlertTime)
                {
                    LocalAlerts.Emplace(Chunk.GetEntity(Index), Selected->Position);
                    LocalAlertOrigins.Add(Location);
                    LocalAlertRanges.Add(Settings->AllyAlertRange);
                    Sense.NextAllyAlertTime = Now + Settings->AllyAlertCooldown;
                }
                continue;
            }
            if ((!bRetaliationOnly || !Target.bHasTarget) &&
                EvidenceTime > Sense.InvestigationFinishedAt && EvidenceTime > Target.EvidenceTime &&
                FVector::DistSquared(Location, EvidencePosition) <= FMath::Square(Settings->TargetLeashDistance))
            {
                ++Target.Revision;
                Target.TargetActor.Reset();
                Target.TargetLocation = EvidencePosition;
                Target.EvidenceTime = EvidenceTime;
                Target.LastSeenTime = EvidenceTime;
                Target.bHasTarget = true;
                Target.bTargetVisible = false;
                continue;
            }
            if (Target.bHasTarget && !Target.TargetActor.IsValid() && Now - Target.EvidenceTime < Settings->TargetMemoryDuration &&
                FVector::DistSquared(Location, Target.TargetLocation) <= FMath::Square(Settings->TargetLeashDistance) &&
                !(Path.ExcludedUntil > Now && FVector::DistSquared(Path.ExcludedPosition, Target.TargetLocation) < FMath::Square(200.0f)))
            {
                Target.bTargetVisible = false;
                continue;
            }
            ClearTarget();
        }

        if (!LocalAlerts.IsEmpty())
        {
            FScopeLock Guard(&AlertLock);
            Alerts.Append(LocalAlerts);
            AlertOrigins.Append(LocalAlertOrigins);
            AlertRanges.Append(LocalAlertRanges);
        }
    });

    if (Alerts.IsEmpty())
    {
        return;
    }

    using FDefinitionKey = TWeakObjectPtr<UBBBMonsterDefinition>;
    TMap<FDefinitionKey, float, FDefaultSetAllocator,
        TWeakObjectPtrMapKeyFuncs<FDefinitionKey, float>> AlertDelayByDefinition;
    MonsterQuery.ForEachEntityChunk(Context, [&AlertDelayByDefinition](FMassExecutionContext& Chunk)
    {
        for (const auto& Network : Chunk.GetFragmentView<FBBBMonsterNetworkFragment>())
        {
            if (!AlertDelayByDefinition.Contains(Network.Definition))
            {
                const auto* Definition = Network.Definition.Get();
                const float Delay = Definition && Definition->TargetAcquisitionMode != EBBBMonsterTargetAcquisitionMode::RetaliationOnly
                    ? Definition->InvestigationAlertDuration : TNumericLimits<float>::Max();
                AlertDelayByDefinition.Add(Network.Definition, Delay);
            }
        }
    });

    const auto& AlertDelay = AlertDelayByDefinition;
    // 只把自己这轮亲眼看见的位置告诉附近同伴 收到的消息不能再传一遍
    MonsterQuery.ParallelForEachEntityChunk(Context, [&Alerts, &AlertOrigins, &AlertRanges, &AlertDelay, Now](FMassExecutionContext& Chunk)
    {
        const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
        const auto Health = Chunk.GetFragmentView<FBBBMonsterHealthFragment>();
        auto Targets = Chunk.GetMutableFragmentView<FBBBMonsterTargetFragment>();
        const auto Networks = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Navigation = Chunk.GetFragmentView<FBBBMonsterNavigationFragment>();
        const auto Perceptions = Chunk.GetFragmentView<FBBBMonsterPerceptionFragment>();
        const auto Mobility = Chunk.GetFragmentView<FBBBMonsterMobilityFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            auto& Target = Targets[Index];
            const float Delay = AlertDelay.FindChecked(Networks[Index].Definition);
            if (Health[Index].CurrentHealth <= 0.0f || (!Mobility.IsEmpty() && Mobility[Index].IsShocked(Now))
                || Target.bHasTarget || Delay == TNumericLimits<float>::Max()
                || Now < Perceptions[Index].InvestigationFinishedAt + Delay)
            {
                continue;
            }
            for (int32 AlertIndex = 0; AlertIndex < Alerts.Num(); ++AlertIndex)
            {
                if (Alerts[AlertIndex].Key == Chunk.GetEntity(Index) || FVector::DistSquared(
                    Transforms[Index].GetTransform().GetLocation(), AlertOrigins[AlertIndex]) > FMath::Square(AlertRanges[AlertIndex]))
                {
                    continue;
                }
                if (Navigation[Index].ExcludedUntil > Now && FVector::DistSquared(
                    Navigation[Index].ExcludedPosition, Alerts[AlertIndex].Value) < FMath::Square(200.0f))
                {
                    continue;
                }
                Target.TargetLocation = Alerts[AlertIndex].Value;
                Target.LastSeenTime = Now;
                Target.EvidenceTime = Now;
                Target.bHasTarget = true;
                Target.bTargetVisible = false;
                Target.TargetActor.Reset();
                ++Target.Revision;
                break;
            }
        }
    });
}
