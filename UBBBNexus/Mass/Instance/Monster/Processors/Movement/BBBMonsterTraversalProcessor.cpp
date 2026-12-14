#include "BBBMonsterTraversalProcessor.h"

#include "BBBMonsterNavigationProcessor.h"
#include "BBBMonsterNavigation.h"
#include "BBBMonsterTraversalGeometry.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterTargetFragment.h"
#include "BBBMonsterLocomotionProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterNavigationSettings.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterTraversalFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterNavigationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterGroundFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMobilityFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehaviorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterClimbLinkActor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"
#include "DrawDebugHelpers.h"
#include "MassActorSubsystem.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "MassExecutionContext.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "Detour/DetourNavMeshQuery.h"
#include "NavLinkCustomInterface.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

namespace
{
    TAutoConsoleVariable<int32> DrawTraversal(TEXT("bbb.Monster.Traversal.Draw"), 0,
        TEXT("显示攀爬入口 台沿 出口及轨迹 0关闭 1全部 2仅活动"), ECVF_Cheat);
}

UBBBMonsterTraversalProcessor::UBBBMonsterTraversalProcessor() : MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    bRequiresGameThreadExecution = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Server | EProcessorExecutionFlags::Standalone);
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Movement;
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterNavigationProcessor::StaticClass()->GetFName());
    ExecutionOrder.ExecuteBefore.Add(UBBBMonsterLocomotionProcessor::StaticClass()->GetFName());
}

void UBBBMonsterTraversalProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>&)
{
    MonsterQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterTraversalFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterNavigationFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterGroundFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterMovementFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterBehaviorFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterMobilityFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterTargetFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterHealthFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
}

void UBBBMonsterTraversalProcessor::Execute(FMassEntityManager&, FMassExecutionContext& Context)
{
    UWorld* World = Context.GetWorld();
    auto* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
    if (!World || !Navigation || Context.GetDeltaTimeSeconds() <= SMALL_NUMBER)
    {
        return;
    }
    const float Now = World->GetTimeSeconds();
    const auto* Budget = GetDefault<UBBBMonsterNavigationSettings>();
    TArray<const AActor*, TInlineAllocator<16>> IgnoredPawns;
    for (auto It = World->GetPlayerControllerIterator(); It; ++It)
    {
        if (It->IsValid() && IsValid(It->Get()->GetPawn()))
        {
            IgnoredPawns.Add(It->Get()->GetPawn());
        }
    }
    TArray<FVector> Occupied;
    MonsterQuery.ForEachEntityChunk(Context, [&Occupied, Now](FMassExecutionContext& Chunk)
    {
        for (const auto& Traversal : Chunk.GetFragmentView<FBBBMonsterTraversalFragment>())
        {
            if (Traversal.Fact.Kind != 0)
            {
                // 前一只已经爬过入口时就可以让下一只进入 不必等整段动画播完
                const float Progress = Traversal.Fact.Duration > SMALL_NUMBER
                    ? (Now - Traversal.Fact.StartedAt) / Traversal.Fact.Duration
                    : 1.0f;
                if (Progress < 0.55f)
                {
                    Occupied.Add(Traversal.Fact.Start);
                    Occupied.Add(Traversal.Fact.End);
                }
            }
        }
    });
    struct FTraversalCandidate
    {
        FMassEntityHandle Entity;
        float RetryAt = 0.0f;
        bool bLinked = false;
    };
    TArray<FTraversalCandidate> Requests;
    MonsterQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Chunk)
    {
        const auto Traversals = Chunk.GetFragmentView<FBBBMonsterTraversalFragment>();
        const auto States = Chunk.GetFragmentView<FBBBMonsterBehaviorFragment>();
        const auto Ground = Chunk.GetFragmentView<FBBBMonsterGroundFragment>();
        const auto Paths = Chunk.GetFragmentView<FBBBMonsterNavigationFragment>();
        const auto Movements = Chunk.GetFragmentView<FBBBMonsterMovementFragment>();
        const auto Targets = Chunk.GetFragmentView<FBBBMonsterTargetFragment>();
        const auto Positions = Chunk.GetFragmentView<FTransformFragment>();
        for (int32 I = 0; I < Traversals.Num(); ++I)
        {
            if (Traversals[I].Fact.Kind != 0 || Now < Traversals[I].RetryAt || !Ground[I].bGrounded
                || (States[I].State != EBBBMonsterBehavior::Chase && States[I].State != EBBBMonsterBehavior::Patrol))
            {
                continue;
            }
            const auto& Body = Movements[I];
            const FVector Location = Positions[I].GetTransform().GetLocation();
            const FVector Feet = Location - FVector(0.0, 0.0, Body.CapsuleHalfHeight + 1.0);
            if (Paths[I].TraversalPoly != 0)
            {
                const float PreFilterRadius = FMath::Max(65.0f, Body.CapsuleRadius + 30.0f);
                if (FVector::DistSquared2D(Location, Paths[I].TraversalEntry) > FMath::Square(PreFilterRadius))
                {
                    continue;
                }
                Requests.Add({Chunk.GetEntity(I), Traversals[I].RetryAt, true});
                continue;
            }
            // 沿现有路线就能走过去时 不再占用额外的攀爬探测次数
            const bool bTargetAbove = States[I].State == EBBBMonsterBehavior::Chase && Targets[I].bHasTarget
                && Targets[I].TargetLocation.Z > Feet.Z + Body.MaxStepHeight + 10.0f
                && FVector::DistSquared2D(Feet, Targets[I].TargetLocation) <= FMath::Square(450.0f);
            const bool bNeedsUnlinkedProbe = !Paths[I].bHasPath || Paths[I].bPartialPath
                || Paths[I].BlockedDuration >= 0.08f || bTargetAbove;
            if (!bNeedsUnlinkedProbe)
            {
                continue;
            }
            Requests.Add({Chunk.GetEntity(I), Traversals[I].RetryAt, false});
        }
    });
    Requests.Sort([](const FTraversalCandidate& A, const FTraversalCandidate& B)
    {
        if (A.bLinked != B.bLinked)
        {
            return A.bLinked;
        }
        return A.RetryAt < B.RetryAt;
    });
    TSet<FMassEntityHandle> Allowed;
    const int32 MaxLinkedEntries = FMath::Max(Budget->MaxTraversalChecksPerFrame * 4, 16);
    int32 LinkedAdded = 0;
    int32 UnlinkedAdded = 0;
    for (const FTraversalCandidate& Candidate : Requests)
    {
        if (Candidate.bLinked)
        {
            if (LinkedAdded < MaxLinkedEntries)
            {
                Allowed.Add(Candidate.Entity);
                ++LinkedAdded;
            }
        }
        else if (UnlinkedAdded < Budget->MaxTraversalChecksPerFrame)
        {
            Allowed.Add(Candidate.Entity);
            ++UnlinkedAdded;
        }
    }
    int32 Checks = 0;
    const auto* NavData = Cast<ARecastNavMesh>(Navigation->GetDefaultNavDataInstance(FNavigationSystem::DontCreate));
    dtNavMeshQuery TraversalQuery;
    const bool bQueryReady = NavData && NavData->GetRecastMesh()
        && !dtStatusFailed(TraversalQuery.init(NavData->GetRecastMesh(), 64));
    const double CheckStart = FPlatformTime::Seconds();
    MonsterQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Chunk)
    {
        auto Transforms = Chunk.GetMutableFragmentView<FTransformFragment>();
        auto Velocities = Chunk.GetMutableFragmentView<FMassVelocityFragment>();
        auto Traversals = Chunk.GetMutableFragmentView<FBBBMonsterTraversalFragment>();
        auto Paths = Chunk.GetMutableFragmentView<FBBBMonsterNavigationFragment>();
        auto Grounds = Chunk.GetMutableFragmentView<FBBBMonsterGroundFragment>();
        const auto Networks = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Movements = Chunk.GetFragmentView<FBBBMonsterMovementFragment>();
        const auto States = Chunk.GetFragmentView<FBBBMonsterBehaviorFragment>();
        const auto Mobility = Chunk.GetFragmentView<FBBBMonsterMobilityFragment>();
        const auto Health = Chunk.GetFragmentView<FBBBMonsterHealthFragment>();
        const auto Actors = Chunk.GetFragmentView<FMassActorFragment>();
        const auto Targets = Chunk.GetFragmentView<FBBBMonsterTargetFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            auto& Traversal = Traversals[Index];
            auto& Fact = Traversal.Fact;
            auto& Path = Paths[Index];
            auto& Ground = Grounds[Index];
            auto& Transform = Transforms[Index].GetMutableTransform();
            auto& Velocity = Velocities[Index].Value;
            const auto* Definition = Networks[Index].Definition.Get();
            if (!Definition)
            {
                continue;
            }
            const auto& Rule = Definition->Traversal;
            const auto& Body = Movements[Index];
            const uint8 RequiredParts = (1 << static_cast<uint8>(EBBBMonsterHitRegion::LeftArm))
                | (1 << static_cast<uint8>(EBBBMonsterHitRegion::RightArm));
            const bool bAble = Rule.bEnabled && Rule.IsValid() && !Mobility[Index].bCrawling
                && !Mobility[Index].IsShocked(Now) && Health[Index].CurrentHealth > 0
                && (Health[Index].DestroyedParts & RequiredParts) == 0;
            FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBMonsterTraversal), false);
            if (Actors[Index].Get())
            {
                Params.AddIgnoredActor(Actors[Index].Get());
            }
            for (const AActor* PlayerPawn : IgnoredPawns)
            {
                Params.AddIgnoredActor(PlayerPawn);
            }
            const FVector Offset(0, 0, Body.CapsuleHalfHeight + 1.0f);
            const auto Capsule = FCollisionShape::MakeCapsule(Body.CapsuleRadius - 0.5f, Body.CapsuleHalfHeight - 0.5f);
            const auto ClearMotion = [&](const FVector& From, const FVector& To)
            {
                FHitResult Hit;
                return !World->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Pawn, Capsule, Params);
            };
            const auto Abort = [&](FName Reason)
            {
                Fact.Kind = 0;
                ++Fact.Serial;
                Traversal.Link.Reset();
                Traversal.Failure = Reason;
                Traversal.RetryAt = Now + Rule.RetrySeconds;
                Ground.bGrounded = false;
                Ground.UnsupportedSince = Now;
                FBBBMonsterNavigation::Reset(Path);
                Path.NextPathRefreshTime = Traversal.RetryAt;
                Velocity.Z = FMath::Min(Velocity.Z, 0.0);
            };
            if (Fact.Kind != 0)
            {
                if (!bAble || (Path.TraversalPoly != 0 && !Traversal.Link.IsValid()) || States[Index].State == EBBBMonsterBehavior::Dead)
                {
                    Abort(TEXT("Interrupted"));
                    continue;
                }
                const float P = FMath::Clamp((Now - Fact.StartedAt) / Fact.Duration, 0.0f, 1.0f);
                const FVector Destination = FBBBMonsterTraversalGeometry::EvaluateFeet(
                    Fact.Start, Fact.Ledge, Fact.End, Body.CapsuleRadius, P) + Offset;
                const FVector Previous = Transform.GetLocation();
                const float PreviousProgress = FMath::Clamp(
                    (Now - Context.GetDeltaTimeSeconds() - Fact.StartedAt) / Fact.Duration, 0.0f, P);
                const int32 Steps = FMath::Clamp(FMath::CeilToInt(FMath::Max(
                    (Destination - Previous).Size() / 10.0, (P - PreviousProgress) * 30.0)), 1, 32);
                bool bClear = true;
                FVector Last = Previous;
                for (int32 Step = 1; Step <= Steps; ++Step)
                {
                    const float SampleProgress = FMath::Lerp(PreviousProgress, P, static_cast<float>(Step) / Steps);
                    const FVector Next = FBBBMonsterTraversalGeometry::EvaluateFeet(
                        Fact.Start, Fact.Ledge, Fact.End, Body.CapsuleRadius, SampleProgress) + Offset;
                    if (!ClearMotion(Last, Next))
                    {
                        bClear = false;
                        break;
                    }
                    Last = Next;
                }
                if (!bClear)
                {
                    Abort(TEXT("CorridorBlocked"));
                    continue;
                }
                Transform.SetLocation(Destination);
                Velocity = (Destination - Previous) / Context.GetDeltaTimeSeconds();
                Ground.bGrounded = false;
                Ground.UnsupportedSince = -1;
                if (P >= 1.0f)
                {
                    FHitResult Floor;
                    if (!World->LineTraceSingleByChannel(Floor, Fact.End + FVector(0, 0, 10), Fact.End - FVector(0, 0, 15), ECC_Pawn, Params)
                        || Floor.ImpactNormal.Z < Body.WalkableFloorZ)
                    {
                        Abort(TEXT("LandingLost"));
                        continue;
                    }
                    Fact.Kind = 0;
                    ++Fact.Serial;
                    Traversal.Link.Reset();
                    Ground.bGrounded = true;
                    Ground.SupportNormal = Floor.ImpactNormal;
                    Ground.UnsupportedSince = -1;
                    Velocity = FVector::ZeroVector;
                    const bool bCurrentPath = bQueryReady && Path.NativePath.IsValid()
                        && Path.NativePath->GetNavigationDataUsed() == NavData && Path.NativePath->IsUpToDate();
                    FBBBMonsterNavigation::FinishTraversal(Path, Fact.End, bCurrentPath ? &TraversalQuery : nullptr);
                    Path.ProgressTime = Now;
                    Path.ProgressPosition = Destination;
                    Path.BlockedDuration = 0;
                    Path.NextPathRefreshTime = Now;
                }
                continue;
            }
            if (!bAble || Now < Traversal.RetryAt || !Ground.bGrounded || Mobility[Index].IsStaggering(Now)
                || Now < Mobility[Index].HitStopEndsAt || (States[Index].State != EBBBMonsterBehavior::Chase
                    && States[Index].State != EBBBMonsterBehavior::Patrol))
            {
                continue;
            }
            const FVector Feet = Transform.GetLocation() - Offset;
            ABBBMonsterClimbLinkActor* Link = nullptr;
            FVector Entry = Feet;
            FVector End = FVector::ZeroVector;
            FVector Ledge = FVector::ZeroVector;
            const bool bLinked = Path.TraversalPoly != 0;
            const float EffectiveEntryTolerance = FMath::Max(Rule.EntryTolerance, Body.CapsuleRadius + 20.0f);
            if (bLinked)
            {
                if (FVector::Dist2D(Feet, Path.TraversalEntry) > EffectiveEntryTolerance + 15.0f
                    || FMath::Abs(Feet.Z - Path.TraversalEntry.Z) > Body.MaxStepHeight + 20.0f)
                {
                    continue;
                }
                auto* Interface = Navigation->GetCustomLink(Path.TraversalLink);
                auto* Component = Interface ? Cast<UActorComponent>(Interface->GetLinkOwner()) : nullptr;
                Link = Interface ? Cast<ABBBMonsterClimbLinkActor>(Interface->GetLinkOwner()) : nullptr;
                if (!Link && Component)
                {
                    Link = Cast<ABBBMonsterClimbLinkActor>(Component->GetOwner());
                }
                if (!Link)
                {
                    Traversal.Failure = TEXT("UnknownLink");
                    Traversal.RetryAt = Now + Rule.RetrySeconds;
                    continue;
                }
                Entry = Link->GetEntry();
                End = Link->GetExit();
                Ledge = Link->GetLedge();
                const float DistToLink = FMath::Min(FVector::Dist2D(Feet, Path.TraversalEntry), FVector::Dist2D(Feet, Entry));
                if (DistToLink > EffectiveEntryTolerance
                    || FMath::Abs(Feet.Z - Entry.Z) > Body.MaxStepHeight + 20.0f)
                {
                    continue;
                }
            }
            if (!Allowed.Contains(Chunk.GetEntity(Index)))
            {
                continue;
            }
            if (!bLinked && (Checks >= Budget->MaxTraversalChecksPerFrame
                || (Checks > 0 && (FPlatformTime::Seconds() - CheckStart) * 1000.0 > Budget->TraversalTimeBudgetMs)))
            {
                continue;
            }
            if (bLinked)
            {
                // 已经找到攀爬入口 先把身体朝向对准入口
                const FVector LinkDir = (End - Entry).GetSafeNormal2D();
                const float LinkAngle = FMath::Abs(FMath::FindDeltaAngleDegrees(Transform.Rotator().Yaw, LinkDir.Rotation().Yaw));
                if (LinkAngle > 35.0f)
                {
                    Transform.SetRotation(UBBBMonsterLocomotionProcessor::TurnTowards(Transform.GetRotation(), LinkDir,
                        Context.GetDeltaTimeSeconds(), Definition->RunTurnRate * 2.5f));
                    Path.ProgressTime = Now;
                    Path.BlockedDuration = 0.0f;
                    Traversal.RetryAt = 0.0f;
                    Traversal.Failure = TEXT("AligningEntry");
                    continue;
                }
            }
            ++Checks;
            Traversal.RetryAt = Now + 0.15f;
            if (!bLinked)
            {
                Traversal.RetryAt = Now + 0.25f + (Chunk.GetEntity(Index).Index % 7) * 0.02f;
                const FVector Goal = Targets[Index].bHasTarget ? Targets[Index].TargetLocation : Path.FollowTarget;
                if (!FBBBMonsterTraversalGeometry::Find(*World, Feet, Goal - Feet, Body, Rule.MaximumHeight, Params, Ledge, End))
                {
                    continue;
                }
            }
            const float Height = Ledge.Z - Feet.Z;
            if (Height <= Body.MaxStepHeight || Height > Rule.MaximumHeight)
            {
                Traversal.Failure = TEXT("HeightOutsideRange");
                Traversal.RetryAt = Now + Rule.RetrySeconds;
                continue;
            }
            if (Occupied.ContainsByPredicate([&](const FVector& Point)
                { return FVector::DistSquared(Point, Entry) < FMath::Square(Body.CapsuleRadius * 2 + 10)
                    || FVector::DistSquared(Point, End) < FMath::Square(Body.CapsuleRadius * 2 + 10); }))
            {
                Traversal.Failure = TEXT("WaitingForEntry");
                Traversal.RetryAt = Now + 0.1f;
                Path.ProgressTime = Now;
                Path.BlockedDuration = 0;
                continue;
            }
            const FVector Direction = (End - Entry).GetSafeNormal2D();
            const float Angle = FMath::Abs(FMath::FindDeltaAngleDegrees(Transform.Rotator().Yaw, Direction.Rotation().Yaw));
            if (Angle > 35.0f)
            {
                Transform.SetRotation(UBBBMonsterLocomotionProcessor::TurnTowards(Transform.GetRotation(), Direction,
                    Context.GetDeltaTimeSeconds(), Definition->RunTurnRate * 2.5f));
                Path.ProgressTime = Now;
                Path.BlockedDuration = 0.0f;
                Traversal.RetryAt = 0.0f;
                Traversal.Failure = TEXT("AligningEntry");
                continue;
            }
            FVector StartFeet = Feet;
            if (bLinked && !FBBBMonsterTraversalGeometry::IsPathClear(*World, StartFeet, Ledge, End, Body, Params))
            {
                if (!StartFeet.Equals(Entry, 2.0)
                    && ClearMotion(StartFeet + Offset, Entry + Offset)
                    && FBBBMonsterTraversalGeometry::IsPathClear(*World, Entry, Ledge, End, Body, Params))
                {
                    StartFeet = Entry;
                }
                else
                {
                    Traversal.Failure = TEXT("NoSafeCorridor");
                    Traversal.RetryAt = Now + 0.5f;
                    continue;
                }
            }
            FBBBMonsterTraversalFact Proposed;
            Proposed.Kind = Height <= Rule.MantleHeight ? 1 : 2;
            Proposed.Serial = Fact.Serial + 1;
            Proposed.StartedAt = Now;
            Proposed.Start = StartFeet;
            Proposed.End = End;
            Proposed.Ledge = Ledge;
            const float Variation = 0.94f + (GetTypeHash(Chunk.GetEntity(Index).Index) % 13) * 0.01f;
            Proposed.Duration = (Proposed.Kind == 1 ? Rule.MantleSeconds : Rule.ClimbSeconds) * Variation;
            Fact = Proposed;
            Traversal.Link = Link;
            Traversal.Failure = NAME_None;
            Traversal.RetryAt = 0.0f;
            if (!Direction.IsNearlyZero())
            {
                Transform.SetRotation(Direction.ToOrientationQuat());
            }
            Occupied.Add(StartFeet);
            Occupied.Add(End);

            Velocity = FVector::ZeroVector;
            Ground.bGrounded = false;
            Ground.UnsupportedSince = -1;
        }
    });
    if (DrawTraversal.GetValueOnGameThread() != 0)
    {
        MonsterQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Chunk)
        {
            const auto Traversals = Chunk.GetFragmentView<FBBBMonsterTraversalFragment>();
            const auto Movements = Chunk.GetFragmentView<FBBBMonsterMovementFragment>();
            const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
            for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
            {
                const auto& T = Traversals[Index];
                if (T.Fact.Kind == 0)
                {
                    if (DrawTraversal.GetValueOnGameThread() == 1 && !T.Failure.IsNone())
                    {
                        DrawDebugString(World, Transforms[Index].GetTransform().GetLocation(), T.Failure.ToString(), nullptr, FColor::Orange, 0, true);
                    }
                    continue;
                }
                FVector Previous = T.Fact.Start;
                for (int32 Sample = 1; Sample <= 24; ++Sample)
                {
                    const FVector Next = FBBBMonsterTraversalGeometry::EvaluateFeet(
                        T.Fact.Start, T.Fact.Ledge, T.Fact.End, Movements[Index].CapsuleRadius, Sample / 24.0f);
                    DrawDebugLine(World, Previous, Next, FColor::Cyan, false, 0, 0, 2);
                    Previous = Next;
                }
                DrawDebugSphere(World, T.Fact.Ledge, 7, 8, FColor::Red, false, 0);
            }
        });
    }
}
