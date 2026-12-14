#include "BBBMonsterAvoidanceProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterSpecialFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpecialDefinition.h"

#include "BBBMonsterNavigationProcessor.h"
#include "BBBMonsterTraversalProcessor.h"
#include "BBBMonsterLocomotionProcessor.h"
#include "BBBMonsterSteering.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehaviorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterCombatFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterTargetFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterAvoidanceFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMovementFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterGroundFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterNavigationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterAuraFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMobilityFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterTraversalFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "MassExecutionContext.h"
#include "NavMesh/RecastHelpers.h"
#include "DetourCrowd/DetourObstacleAvoidance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

UBBBMonsterAvoidanceProcessor::UBBBMonsterAvoidanceProcessor() : MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    // 玩家位置优先读本帧快照 允许调度到工作线程 实际在哪个线程执行由 Mass 决定
    bRequiresGameThreadExecution = false;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Movement;
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterTraversalProcessor::StaticClass()->GetFName());
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Server | EProcessorExecutionFlags::Standalone);
}

void UBBBMonsterAvoidanceProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    // 读取位置和速度来找邻居 这里只写避让结果 不直接移动实体
    MonsterQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterAvoidanceFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterBehaviorFragment>(EMassFragmentAccess::ReadOnly);
    // Optional 表示缺少这列数据也能参加查询 读取前再确认这一块里有没有
    MonsterQuery.AddRequirement<FBBBMonsterCombatFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddRequirement<FBBBMonsterTargetFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddRequirement<FBBBMonsterNavigationFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterMovementFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterGroundFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterMobilityFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterTraversalFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterSpecialFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddRequirement<FBBBMonsterAuraFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
    MonsterQuery.AddSubsystemRequirement<UBBBMonsterFrameSnapshotSubsystem>(EMassFragmentAccess::ReadOnly);
}

void UBBBMonsterAvoidanceProcessor::Execute(FMassEntityManager&, FMassExecutionContext& Context)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(BBBMonsterAvoidance);
    UWorld* World = Context.GetWorld();
    FBBBMonsterProfileScope ProfileScope(World, EBBBMonsterProfileSlot::Avoidance);
    const auto* SnapshotSubsystem = World ? World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>() : nullptr;
    const bool bUseSnapshot = SnapshotSubsystem && SnapshotSubsystem->GetSnapshot().bValid;
    const float Now = bUseSnapshot ? SnapshotSubsystem->GetSnapshot().WorldTime : (World ? World->GetTimeSeconds() : 0.0f);
    const float Dt = bUseSnapshot ? SnapshotSubsystem->GetSnapshot().DeltaTime : Context.GetDeltaTimeSeconds();
    const uint32 FrameIndex = bUseSnapshot ? SnapshotSubsystem->GetSnapshot().FrameIndex : 0u;
    // 网格缩小要查的范围 MaxNeighbors 限制最后参与计算的邻居数
    constexpr double CellSize = 250.0;
    constexpr int32 MaxNeighbors = 16;
    const auto FindCell = [CellSize](const FVector& Position)
    {
        return FIntPoint(FMath::FloorToInt(Position.X / CellSize), FMath::FloorToInt(Position.Y / CellSize));
    };

    TArray<FVector, TInlineAllocator<16>> LocalPlayerLocations;
    const TArray<FVector, TInlineAllocator<16>>* PlayerLocationsPtr = nullptr;
    if (bUseSnapshot)
    {
        PlayerLocationsPtr = &SnapshotSubsystem->GetSnapshot().PlayerLocations;
    }
    else
    {
        if (World && IsInGameThread())
        {
            for (auto It = World->GetPlayerControllerIterator(); It; ++It)
            {
                const APawn* Pawn = It->IsValid() ? It->Get()->GetPawn() : nullptr;
                if (IsValid(Pawn) && Pawn->CanBeDamaged())
                {
                    LocalPlayerLocations.Add(Pawn->GetActorLocation());
                }
            }
        }
        PlayerLocationsPtr = &LocalPlayerLocations;
    }
    const auto& ReadPlayers = *PlayerLocationsPtr;

    // 仅清空上帧用过的空间桶并保留内层数组容量 避免每帧堆分配
    for (const FIntPoint& Key : ActiveBucketKeys)
    {
        if (auto* List = CachedBuckets.Find(Key))
        {
            List->Reset();
        }
    }
    ActiveBucketKeys.Reset();
    auto& Buckets = CachedBuckets;
    auto& UsedKeys = ActiveBucketKeys;
    const auto BuildNeighbors = [&Buckets, &UsedKeys, &FindCell, &ReadPlayers, Now, Dt](FMassExecutionContext& Chunk)
    {
        const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
        const auto Velocities = Chunk.GetFragmentView<FMassVelocityFragment>();
        const auto States = Chunk.GetFragmentView<FBBBMonsterBehaviorFragment>();
        const auto Combats = Chunk.GetFragmentView<FBBBMonsterCombatFragment>();
        const auto Targets = Chunk.GetFragmentView<FBBBMonsterTargetFragment>();
        const auto Paths = Chunk.GetFragmentView<FBBBMonsterNavigationFragment>();
        const auto Bodies = Chunk.GetFragmentView<FBBBMonsterMovementFragment>();
        const auto Grounds = Chunk.GetFragmentView<FBBBMonsterGroundFragment>();
        const auto Injuries = Chunk.GetFragmentView<FBBBMonsterMobilityFragment>();
        const auto Auras = Chunk.GetFragmentView<FBBBMonsterAuraFragment>();
        const auto Rules = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Traversals = Chunk.GetFragmentView<FBBBMonsterTraversalFragment>();
        auto Crowds = Chunk.GetMutableFragmentView<FBBBMonsterAvoidanceFragment>();
        for (int32 I = 0; I < Chunk.GetNumEntities(); ++I)
        {
            auto& C = Crowds[I];
            C.DesiredVelocity = FVector::ZeroVector;
            C.VelocitySamples = 0;
            if (States[I].State == EBBBMonsterBehavior::Dead || Traversals[I].Fact.Kind != 0 || !Rules[I].Definition.IsValid())
            {
                C.RecommendedVelocity = FVector::ZeroVector;
                C.SeparationVelocity = FVector::ZeroVector;
                C.bCrowdConstrained = false;
                C.NeighborCount = 0;
                C.bHasCachedVelocity = false;
                continue;
            }
            const auto& Rule = *Rules[I].Definition;
            const auto& Body = Bodies[I];
            const auto& Injury = Injuries[I];
            const bool bPatrol = States[I].State == EBBBMonsterBehavior::Patrol;
            const bool bChase = States[I].State == EBBBMonsterBehavior::Chase;
            const bool bAttackWindup = States[I].State == EBBBMonsterBehavior::Attack
                && !Combats.IsEmpty() && !Combats[I].bHitAttempted;
            const auto Specials = Chunk.GetFragmentView<FBBBMonsterSpecialFragment>();
            const bool bSpecialMove = !Specials.IsEmpty() && Specials[I].Fact.HoldsMovement();
            const FVector Location = Transforms[I].GetTransform().GetLocation();
            if (!bSpecialMove && bAttackWindup && !Targets.IsEmpty() && Targets[I].bHasTarget && !Injury.IsStaggering(Now)
                && Now >= Injury.HitStopEndsAt && (!Injury.bCrawling || Now >= Injury.CrawlStartedAt + Rule.CrawlTransitionDuration))
            {
                // 攻击前摇带 0.22s 提前量积极前扑贴近，克制玩家在尸群中贴脸转圈绕行永远打不到的问题
                FVector AimLocation = Targets[I].TargetLocation;
                if (const AActor* TargetActor = Targets[I].TargetActor.Get(); IsValid(TargetActor))
                {
                    FVector TargetVel = TargetActor->GetVelocity();
                    TargetVel.Z = 0.0;
                    AimLocation += TargetVel.GetClampedToMaxSize(700.0) * 0.22;
                }
                const FVector ToTarget = AimLocation - Location;
                const float Dist2D = ToTarget.Size2D();
                if (Dist2D > 45.0f)
                {
                    const bool bTank = Rule.Special && Rule.Special->Kind == EBBBMonsterSpecialKind::Tank;
                    const float LungeBase = Injury.bCrawling ? Rule.CrawlSpeed
                        : (bTank ? Body.WalkSpeed : FMath::Max(Body.RunSpeed, 340.0f));
                    const float LungeScale = FMath::GetMappedRangeValueClamped(FVector2D(45.0f, 130.0f), FVector2D(0.55f, 1.05f), Dist2D);
                    C.DesiredVelocity = ToTarget.GetSafeNormal2D() * (LungeBase * LungeScale * Injury.GetSpeedRatio(Now));
                }
            }
            else if (!bSpecialMove && (bPatrol || bChase) && Paths[I].bHasPath && !Paths[I].bReachedDestination && !Injury.IsStaggering(Now)
                && Now >= Injury.HitStopEndsAt && (!Injury.bCrawling || Now >= Injury.CrawlStartedAt + Rule.CrawlTransitionDuration))
            {
                const auto Gait = UBBBMonsterLocomotionProcessor::SelectGait(Body, Paths[I].RemainingDistance, bPatrol);
                float Speed = bPatrol ? Body.PatrolSpeed : Gait == EBBBMonsterGait::Walk ? (bChase && Body.MaxGait == EBBBMonsterGait::Walk
                    ? Body.WalkerChaseWalkSpeed : Body.WalkSpeed) : Gait == EBBBMonsterGait::Run ? Body.RunSpeed : Body.SprintSpeed;
                if (Injury.bCrawling)
                {
                    Speed = Rule.CrawlSpeed;
                }
                Speed *= Injury.GetSpeedRatio(Now);
                if (!Specials.IsEmpty() && Rule.Special && Rule.Special->Kind == EBBBMonsterSpecialKind::Stalker && !Injury.bCrawling)
                {
                    const float StalkFloor = FMath::Max(Body.RunSpeed, Body.SprintSpeed * 0.85f) * Injury.GetSpeedRatio(Now);
                    if (Specials[I].Fact.Phase == 5 || bChase)
                    {
                        Speed = FMath::Max(Speed, StalkFloor);
                    }
                    if (Specials[I].Fact.Phase == 6)
                    {
                        Speed = FMath::Max(Rule.Special->RushSpeed, Body.SprintSpeed) * Injury.GetSpeedRatio(Now);
                    }
                }
                if (Auras[I].FrenzyEndsAt > Now)
                {
                    Speed *= 1.25f;
                }
                if (bPatrol)
                {
                    Speed = FMath::Min(Speed, FMath::Sqrt(2 * Body.Deceleration * FMath::Max(0.0f, Paths[I].RemainingDistance - 10)));
                }
                float Accelerated = UBBBMonsterLocomotionProcessor::CalculateSpeed(Body, Velocities[I].Value.Size2D(), Speed,
                    Paths[I].RemainingDistance, Dt + Grounds[I].DeferredMovementSeconds);
                if (Now < Injury.SlowRecoveryStartedAt)
                {
                    Accelerated = FMath::Min(Accelerated, Speed);
                }
                const FVector GoalDelta = Paths[I].FollowTarget - Location;
                FVector Direction = GoalDelta.GetSafeNormal2D();
                const bool bCurvedTravel = !Injury.bCrawling && Paths[I].TraversalPoly == 0
                    && (Specials.IsEmpty() || Specials[I].Fact.Phase == 0);
                if (bCurvedTravel)
                {
                    const float ArrivalDistance = bChase ? Rule.AttackRange + Body.CapsuleRadius : 10.0f;
                    Direction = FBBBMonsterSteering::ApplyTravelCurve(GoalDelta, Rule, Rules[I].InstanceId,
                        Now, Paths[I].RemainingDistance, ArrivalDistance, Body.CapsuleRadius, Gait != EBBBMonsterGait::Walk);
                }
                C.DesiredVelocity = Direction * Accelerated;
            }
            // 超过 42m 的远端僵尸不在任何运行 RVO 实体的 35m+5m 邻域内，免插空间桶省哈希与邻域遍历开销
            if (!ReadPlayers.IsEmpty())
            {
                bool bNearAnyPlayer = false;
                for (const FVector& PlayerLoc : ReadPlayers)
                {
                    if (FVector::DistSquared(Location, PlayerLoc) <= FMath::Square(4200.0))
                    {
                        bNearAnyPlayer = true;
                        break;
                    }
                }
                if (!bNearAnyPlayer)
                {
                    continue;
                }
            }
            const FIntPoint Cell = FindCell(Location);
            auto& CellList = Buckets.FindOrAdd(Cell);
            if (CellList.IsEmpty())
            {
                UsedKeys.Add(Cell);
            }
            CellList.Emplace(Chunk.GetEntity(I), Location, Velocities[I].Value,
                C.DesiredVelocity, C.CollisionRadius, Injury.bCrawling ? Rule.CrawlCapsuleHalfHeight : Body.CapsuleHalfHeight);
        }
    };
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(BBBMonsterAvoidanceBuildNeighbors);
        // 先把参与计算的邻居登记完 再给每只小怪算速度
        // 否则先遍历到的小怪就看不到后登记的邻居
        MonsterQuery.ForEachEntityChunk(Context, BuildNeighbors);
    }
    const auto& NeighborsByCell = Buckets;
    TRACE_CPUPROFILER_EVENT_SCOPE(BBBMonsterAvoidanceResolve);
    const float VelocitySmoothAlpha = 1.0f - FMath::Exp(-FMath::Max(Dt, 0.0f) / 0.075f);
    // 各个 Chunk 读同一份邻居表 每个任务只写自己这一块的避让结果
    MonsterQuery.ParallelForEachEntityChunk(Context, [&NeighborsByCell, &FindCell, &ReadPlayers, FrameIndex, Now, VelocitySmoothAlpha](FMassExecutionContext& Chunk)
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(BBBMonsterAvoidanceChunk);
        // 采样器归当前 Chunk 使用 能直接算出结果时就不创建
        TUniquePtr<dtObstacleAvoidanceQuery> Sampler;
        const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
        const auto Velocities = Chunk.GetFragmentView<FMassVelocityFragment>();
        const auto States = Chunk.GetFragmentView<FBBBMonsterBehaviorFragment>();
        const auto Paths = Chunk.GetFragmentView<FBBBMonsterNavigationFragment>();
        const auto Bodies = Chunk.GetFragmentView<FBBBMonsterMovementFragment>();
        auto Crowds = Chunk.GetMutableFragmentView<FBBBMonsterAvoidanceFragment>();
        for (int32 I = 0; I < Chunk.GetNumEntities(); ++I)
        {
            auto& C = Crowds[I];
            const FVector Location = Transforms[I].GetTransform().GetLocation();
            const FMassEntityHandle Self = Chunk.GetEntity(I);
            const FVector PrevRecommended = C.RecommendedVelocity;
            const bool bHadPrevVelocity = C.bHasCachedVelocity;

            if (C.DesiredVelocity.IsNearlyZero())
            {
                C.RecommendedVelocity = FVector::ZeroVector;
                C.SeparationVelocity = FVector::ZeroVector;
                C.bCrowdConstrained = false;
                C.NeighborCount = 0;
                C.bHasCachedVelocity = false;
                C.FlankUntilTime = -1.0f;
                // 玩家附近的待机小怪也需要彼此让开 远处静止的不用做这轮检查
                if (!ReadPlayers.IsEmpty() && States[I].State != EBBBMonsterBehavior::Dead && States[I].State != EBBBMonsterBehavior::Attack)
                {
                    double StationaryNearestPlayerDistSq = TNumericLimits<double>::Max();
                    for (const FVector& PlayerLoc : ReadPlayers)
                    {
                        StationaryNearestPlayerDistSq = FMath::Min(StationaryNearestPlayerDistSq, FVector::DistSquared(Location, PlayerLoc));
                    }
                    if (StationaryNearestPlayerDistSq <= FMath::Square(1200.0))
                    {
                        const float OverlapSearch = FMath::Min(C.CollisionRadius * 2.2f + 12.0f, 150.0f);
                        const double OverlapSearchSq = FMath::Square(static_cast<double>(OverlapSearch));
                        const FIntPoint MinCell = FindCell(Location - FVector(OverlapSearch));
                        const FIntPoint MaxCell = FindCell(Location + FVector(OverlapSearch));
                        for (int32 X = MinCell.X; X <= MaxCell.X; ++X)
                        {
                            for (int32 Y = MinCell.Y; Y <= MaxCell.Y; ++Y)
                            {
                                if (const auto* Neighbors = NeighborsByCell.Find(FIntPoint(X, Y)))
                                {
                                    for (const auto& N : *Neighbors)
                                    {
                                        if (N.Get<0>() == Self)
                                        {
                                            continue;
                                        }
                                        const double DistSq = FVector::DistSquared2D(Location, N.Get<1>());
                                        if (DistSq > OverlapSearchSq
                                            || FMath::Abs(Location.Z - N.Get<1>().Z) >= FMath::Min(Bodies[I].CapsuleHalfHeight, N.Get<5>()) * 1.5f)
                                        {
                                            continue;
                                        }
                                        const float Distance = FMath::Sqrt(static_cast<float>(DistSq));
                                        const float Combined = C.CollisionRadius + N.Get<4>();
                                        const float Overlap = Combined + 4.0f - Distance;
                                        if (Overlap > 0.0f)
                                        {
                                            FVector Away = Location - N.Get<1>();
                                            Away.Z = 0.0;
                                            if (Distance < 0.01f)
                                            {
                                                Away = FVector(Self.Index < N.Get<0>().Index ? -1.0f : 1.0f, 0.0f, 0.0f);
                                            }
                                            C.SeparationVelocity += Away.GetSafeNormal2D() * FMath::Min(95.0f, Overlap * 4.5f);
                                            ++C.NeighborCount;
                                        }
                                    }
                                }
                            }
                        }
                        C.SeparationVelocity = C.SeparationVelocity.GetClampedToMaxSize(95.0f);
                    }
                }
                continue;
            }

            if (States[I].State == EBBBMonsterBehavior::Attack)
            {
                // 动作正在前扑时保持原来的移动方向 避免被同伴推偏
                C.RecommendedVelocity = C.DesiredVelocity;
                C.SeparationVelocity = FVector::ZeroVector;
                C.bCrowdConstrained = false;
                C.NeighborCount = 0;
                C.bHasCachedVelocity = true;
                continue;
            }

            // 离玩家越远越少重算 中间几帧可以复用已有的建议速度
            double NearestPlayerDistSq = TNumericLimits<double>::Max();
            FVector NearestPlayerLoc = FVector::ZeroVector;
            for (const FVector& PlayerLoc : ReadPlayers)
            {
                const double DistSq = FVector::DistSquared(Location, PlayerLoc);
                if (DistSq < NearestPlayerDistSq)
                {
                    NearestPlayerDistSq = DistSq;
                    NearestPlayerLoc = PlayerLoc;
                }
            }
            if (!ReadPlayers.IsEmpty())
            {
                if (NearestPlayerDistSq > FMath::Square(3500.0))
                {
                    C.RecommendedVelocity = C.DesiredVelocity;
                    C.SeparationVelocity = FVector::ZeroVector;
                    C.bCrowdConstrained = false;
                    C.NeighborCount = 0;
                    C.bHasCachedVelocity = true;
                    continue;
                }
                const uint32 Cadence = NearestPlayerDistSq > FMath::Square(2500.0) ? 4u
                    : (NearestPlayerDistSq > FMath::Square(1200.0) ? 2u : 1u);
                const bool bDirectionShifted = !C.RecommendedVelocity.IsNearlyZero()
                    && FVector::DotProduct(C.RecommendedVelocity.GetSafeNormal2D(), C.DesiredVelocity.GetSafeNormal2D()) < 0.82f;
                if (Cadence > 1u && C.bHasCachedVelocity && !bDirectionShifted
                    && ((static_cast<uint32>(Self.Index) + FrameIndex) % Cadence) != 0u)
                {
                    const float MaxSpeed = C.DesiredVelocity.Size();
                    if (!C.RecommendedVelocity.IsNearlyZero())
                    {
                        C.RecommendedVelocity = C.RecommendedVelocity.GetClampedToMaxSize(MaxSpeed);
                    }
                    else
                    {
                        C.RecommendedVelocity = C.DesiredVelocity;
                    }
                    continue;
                }
            }

            C.RecommendedVelocity = FVector::ZeroVector;
            C.SeparationVelocity = FVector::ZeroVector;
            C.bCrowdConstrained = false;
            C.NeighborCount = 0;
            C.bHasCachedVelocity = true;
            const float Search = FMath::Clamp(FMath::Max(C.NeighborSearchRadius, C.DesiredVelocity.Size() * 0.7f), 180.0f, 500.0f);
            const double SearchSquared = FMath::Square(static_cast<double>(Search));
            const FIntPoint MinCell = FindCell(Location - FVector(Search));
            const FIntPoint MaxCell = FindCell(Location + FVector(Search));
            TArray<TPair<double, const TArray<FNeighbor>*>, TInlineAllocator<25>> NearbyBuckets;
            for (int32 X = MinCell.X; X <= MaxCell.X; ++X)
            {
                for (int32 Y = MinCell.Y; Y <= MaxCell.Y; ++Y)
                {
                    const double Dx = Location.X - FMath::Clamp(Location.X, X * CellSize, X * CellSize + CellSize);
                    const double Dy = Location.Y - FMath::Clamp(Location.Y, Y * CellSize, Y * CellSize + CellSize);
                    const double MinDistanceSquared = FMath::Square(Dx) + FMath::Square(Dy);
                    if (MinDistanceSquared > SearchSquared)
                    {
                        continue;
                    }
                    if (const auto* Neighbors = NeighborsByCell.Find(FIntPoint(X, Y)))
                    {
                        NearbyBuckets.Emplace(MinDistanceSquared, Neighbors);
                    }
                }
            }
            NearbyBuckets.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; });

            using FCandidate = TPair<double, const FNeighbor*>;
            const auto IsCloser = [](const FCandidate& A, const FCandidate& B)
            {
                return A.Key < B.Key || (A.Key == B.Key && A.Value->Get<0>().Index < B.Value->Get<0>().Index);
            };
            const auto IsFarther = [&IsCloser](const FCandidate& A, const FCandidate& B)
            {
                return IsCloser(B, A);
            };
            // 候选满了以后堆顶是最远的一个 新来的更近才需要替换
            TArray<FCandidate, TInlineAllocator<MaxNeighbors>> Closest;
            for (const auto& Bucket : NearbyBuckets)
            {
                // 桶内最短距离已超过当前最远的入选邻居时 可跳过剩余桶
                if (Closest.Num() == MaxNeighbors && Bucket.Key > Closest.HeapTop().Key)
                {
                    break;
                }
                for (const auto& N : *Bucket.Value)
                {
                    const double DistanceSquared = FVector::DistSquared2D(Location, N.Get<1>());
                    if (N.Get<0>() == Self || DistanceSquared > SearchSquared
                        || FMath::Abs(Location.Z - N.Get<1>().Z) >= FMath::Min(Bodies[I].CapsuleHalfHeight, N.Get<5>()) * 1.5f)
                    {
                        continue;
                    }
                    const FCandidate Candidate(DistanceSquared, &N);
                    if (Closest.Num() == MaxNeighbors)
                    {
                        if (!IsCloser(Candidate, Closest.HeapTop()))
                        {
                            continue;
                        }
                        Closest.HeapPopDiscard(IsFarther, EAllowShrinking::No);
                    }
                    Closest.HeapPush(Candidate, IsFarther);
                }
            }
            Closest.Sort(IsCloser);
            C.NeighborCount = Closest.Num();
            if (Closest.IsEmpty() && Paths[I].Walls.IsEmpty())
            {
                C.RecommendedVelocity = C.DesiredVelocity;
                continue;
            }

            // 双侧墙边和同向领队都成立时让行进中的后排顺序跟随
            const FVector Forward = C.DesiredVelocity.GetSafeNormal2D();
            const FVector Side(-Forward.Y, Forward.X, 0);
            const auto& Path = Paths[I];
            const double Radius = C.CollisionRadius;
            if (!Closest.IsEmpty() && Path.TraversalPoly == 0 && Path.Walls.Num() >= 4)
            {
                double LeftWall = TNumericLimits<double>::Max();
                double RightWall = TNumericLimits<double>::Max();
                for (int32 W = 0; W + 1 < Path.Walls.Num() && W < 48; W += 2)
                {
                    const auto& A = Path.Walls[W];
                    const auto& B = Path.Walls[W + 1];
                    if (FMath::Abs(FVector::DotProduct((B - A).GetSafeNormal2D(), Forward)) < 0.8)
                    {
                        continue;
                    }
                    const auto WallPoint = FMath::ClosestPointOnSegment2D(FVector2D(Location), FVector2D(A), FVector2D(B));
                    const FVector Delta(WallPoint.X - Location.X, WallPoint.Y - Location.Y, 0.0);
                    if (FMath::Abs(FVector::DotProduct(Delta, Forward)) > Radius)
                    {
                        continue;
                    }
                    const double Offset = FVector::DotProduct(Delta, Side);
                    if (Offset < 0)
                    {
                        LeftWall = FMath::Min(LeftWall, -Offset);
                    }
                    else
                    {
                        RightWall = FMath::Min(RightWall, Offset);
                    }
                }
                if (LeftWall + RightWall < Radius * 2.6)
                {
                    const FNeighbor* Leader = nullptr;
                    double LeaderGap = TNumericLimits<double>::Max();
                    bool bCrossTraffic = false;
                    for (const auto& Entry : Closest)
                    {
                        const auto& N = *Entry.Value;
                        const FVector Offset = N.Get<1>() - Location;
                        const double Along = FVector::DotProduct(Offset, Forward);
                        const double Lateral = FMath::Abs(FVector::DotProduct(Offset, Side));
                        const double Combined = Radius + N.Get<4>();
                        if (FMath::Abs(Along) < Combined * 2.0 && Lateral < Combined * 1.5
                            && !N.Get<3>().IsNearlyZero() && FVector::DotProduct(N.Get<3>().GetSafeNormal2D(), Forward) < 0.75)
                        {
                            bCrossTraffic = true;
                        }
                        if (Along <= 0 || Along > Combined * 3.0 || Lateral > Combined * 0.7)
                        {
                            continue;
                        }
                        if (Along < LeaderGap)
                        {
                            Leader = &N;
                            LeaderGap = Along;
                        }
                    }
                    if (Leader && !bCrossTraffic && LeaderGap > Radius + Leader->Get<4>() + 1.0)
                    {
                        const double Clearance = FMath::Max(0.0, LeaderGap - Radius - Leader->Get<4>() - 5.0);
                        const double LeaderSpeed = FMath::Max(0.0, FVector::DotProduct(Leader->Get<2>(), Forward));
                        const double Allowed = FMath::Min(C.DesiredVelocity.Size2D(), LeaderSpeed + Clearance * 3.0);
                        C.RecommendedVelocity = Forward * Allowed;
                        C.bCrowdConstrained = Allowed < C.DesiredVelocity.Size2D() * 0.5;
                        continue;
                    }
                }
            }

            // 距离较远时只处理同伴之间的分离 跳过后面的速度采样
            const bool bFarPureSeparation = !ReadPlayers.IsEmpty() && !ReadPlayers.ContainsByPredicate([&Location](const FVector& PlayerLoc)
            {
                return FVector::DistSquared(Location, PlayerLoc) <= FMath::Square(2500.0);
            });
            if (bFarPureSeparation)
            {
                for (const auto& Entry : Closest)
                {
                    const auto& N = *Entry.Value;
                    FVector Away = Location - N.Get<1>();
                    Away.Z = 0;
                    const float Distance = FMath::Sqrt(Entry.Key);
                    const float Overlap = C.CollisionRadius + N.Get<4>() + 6.0f - Distance;
                    if (Overlap > 0.0f)
                    {
                        if (Distance < 0.01f)
                        {
                            Away = FVector(Chunk.GetEntity(I).Index < N.Get<0>().Index ? -1.0f : 1.0f, 0.0f, 0.0f);
                        }
                        C.SeparationVelocity += Away.GetSafeNormal2D() * FMath::Min(80.0f, Overlap * 5.0f);
                    }
                }
                C.SeparationVelocity = C.SeparationVelocity.GetClampedToMaxSize(80.0f);
                const float MaxSpeed = C.DesiredVelocity.Size();
                C.RecommendedVelocity = (C.DesiredVelocity + C.SeparationVelocity * FMath::Min(C.AvoidanceWeight, 2.0f)).GetClampedToMaxSize(MaxSpeed);
                C.RecommendedVelocity.Z = 0.0;
                C.bCrowdConstrained = C.NeighborCount > 0 && C.RecommendedVelocity.SizeSquared() < C.DesiredVelocity.SizeSquared() * 0.25;
                continue;
            }

            if (!Sampler)
            {
                Sampler = MakeUnique<dtObstacleAvoidanceQuery>();
                if (!Sampler->init(MaxNeighbors, 24, 0))
                {
                    return;
                }
            }
            Sampler->reset();
            const bool bInSiegeZone = !ReadPlayers.IsEmpty() && NearestPlayerDistSq < FMath::Square(550.0);
            const bool bChasing = States[I].State == EBBBMonsterBehavior::Chase;
            FVector HardSeparation = FVector::ZeroVector;
            FVector SoftSeparation = FVector::ZeroVector;
            for (const auto& Entry : Closest)
            {
                const auto& N = *Entry.Value;
                const auto Position = Unreal2RecastPoint(N.Get<1>());
                const auto Velocity = Unreal2RecastPoint(FVector(N.Get<2>().X, N.Get<2>().Y, 0));
                const auto Desired = Unreal2RecastPoint(N.Get<3>());
                // 用各自的身体半径留出空间 避免围上来时模型互相穿进去
                const float EffectiveRadius = bInSiegeZone ? N.Get<4>() * 0.96f : N.Get<4>();
                Sampler->addCircle(&Position.X, EffectiveRadius, &Velocity.X, &Desired.X);
                FVector Away = Location - N.Get<1>();
                Away.Z = 0;
                const float Distance = FMath::Sqrt(Entry.Key);
                const float Combined = C.CollisionRadius + N.Get<4>();
                const float Overlap = (Combined + 12.0f) - Distance;
                if (Overlap > 0.0f)
                {
                    if (Distance < 0.01f)
                    {
                        Away = FVector(Chunk.GetEntity(I).Index < N.Get<0>().Index ? -1 : 1, 0, 0);
                    }
                    const FVector AwayDir = Away.GetSafeNormal2D();
                    if (Distance < Combined)
                    {
                        const float DeepMultiplier = Distance < Combined * 0.88f ? 1.5f : 1.0f;
                        HardSeparation += AwayDir * FMath::Min(150.0f, Overlap * 6.5f * DeepMultiplier);
                    }
                    else
                    {
                        SoftSeparation += AwayDir * FMath::Min(80.0f, Overlap * 4.5f);
                    }
                }
            }
            const bool bApproachingClimbEntry = Paths[I].TraversalPoly != 0
                && FVector::DistSquared2D(Location, Paths[I].TraversalEntry) <= FMath::Square(160.0f);
            if (!bApproachingClimbEntry)
            {
                for (int32 W = 0; W + 1 < Paths[I].Walls.Num() && W < 48; W += 2)
                {
                    const auto A = Unreal2RecastPoint(Paths[I].Walls[W]);
                    const auto B = Unreal2RecastPoint(Paths[I].Walls[W + 1]);
                    Sampler->addSegment(&A.X, &B.X);
                }
            }
            // 靠墙时去掉会把小怪继续推向墙面的那部分速度
            const auto ProjectOutOfWalls = [&](FVector& Sep)
            {
                if (Sep.IsNearlyZero() || bApproachingClimbEntry || Paths[I].Walls.Num() < 2)
                {
                    return;
                }
                const float WallReachSq = FMath::Square(C.CollisionRadius * 2.5f);
                for (int32 W = 0; W + 1 < Paths[I].Walls.Num() && W < 48; W += 2)
                {
                    const FVector2D ClosestPt = FMath::ClosestPointOnSegment2D(
                        FVector2D(Location), FVector2D(Paths[I].Walls[W]), FVector2D(Paths[I].Walls[W + 1]));
                    const FVector ToWall(ClosestPt.X - Location.X, ClosestPt.Y - Location.Y, 0.0);
                    const double DistSq = ToWall.SizeSquared2D();
                    if (DistSq > WallReachSq || DistSq < 1e-4)
                    {
                        continue;
                    }
                    const FVector IntoWall = ToWall / FMath::Sqrt(DistSq);
                    const double IntoMag = FVector::DotProduct(Sep, IntoWall);
                    if (IntoMag > 0.0)
                    {
                        Sep -= IntoWall * IntoMag;
                    }
                }
            };
            HardSeparation = HardSeparation.GetClampedToMaxSize(150.0f);
            SoftSeparation = SoftSeparation.GetClampedToMaxSize(80.0f);
            ProjectOutOfWalls(HardSeparation);
            ProjectOutOfWalls(SoftSeparation);
            const float MaxSpeed = C.DesiredVelocity.Size();
            const FVector BoundedSoft = SoftSeparation.GetClampedToMaxSize(MaxSpeed * 0.45f);
            C.SeparationVelocity = (HardSeparation + BoundedSoft).GetClampedToMaxSize(150.0f);
            const FVector Intent = (C.DesiredVelocity + C.SeparationVelocity * FMath::Min(C.AvoidanceWeight, 2.0f)).GetClampedToMaxSize(MaxSpeed);
            const auto Position = Unreal2RecastPoint(Location);
            const auto Velocity = Unreal2RecastPoint(FVector(Velocities[I].Value.X, Velocities[I].Value.Y, 0));
            const auto Desired = Unreal2RecastPoint(Intent);
            dtObstacleAvoidanceParams Params{};
            Params.velBias = 0.4;
            Params.weightDesVel = 2;
            Params.weightCurVel = 0.75;
            Params.weightSide = 0.75;
            Params.weightToi = 2.5;
            Params.horizTime = 0.7;
            Params.sideBiasThreshold = 0.05;
            Params.weightRightBias = 0.1;
            Params.patternIdx = 0xff;
            Params.adaptiveDivs = 7;
            Params.adaptiveRings = 2;
            Params.adaptiveDepth = 3;
            dtReal Result[3] = {};
            const float SelfRadius = bInSiegeZone ? C.CollisionRadius * 0.96f : C.CollisionRadius;
            C.VelocitySamples = Sampler->sampleVelocityAdaptive(&Position.X, SelfRadius, MaxSpeed, 1,
                &Velocity.X, &Desired.X, Result, &Params);
            FVector SolvedVelocity = (Recast2UnrealPoint(Result) + C.SeparationVelocity).GetClampedToMaxSize(MaxSpeed);
            SolvedVelocity.Z = 0;
            // 被前面的同伴堵住时试着从侧面绕 保留一小段时间的方向 避免来回变向
            const bool bNeedFlank = bChasing && C.NeighborCount > 0
                && SolvedVelocity.SizeSquared() < C.DesiredVelocity.SizeSquared() * (bInSiegeZone ? 0.35 : 0.22);
            if (bNeedFlank && Now >= C.FlankUntilTime)
            {
                C.FlankSign = (Self.Index & 1) == 0 ? 1.0f : -1.0f;
                C.FlankUntilTime = Now + 0.45f;
            }
            if (bChasing && Now < C.FlankUntilTime)
            {
                const FVector FlankForward = bInSiegeZone
                    ? (NearestPlayerLoc - Location).GetSafeNormal2D()
                    : C.DesiredVelocity.GetSafeNormal2D();
                if (!FlankForward.IsNearlyZero())
                {
                    FVector FlankPush(-FlankForward.Y * C.FlankSign, FlankForward.X * C.FlankSign, 0.0f);
                    FlankPush *= MaxSpeed * (bInSiegeZone ? 0.55f : 0.45f);
                    ProjectOutOfWalls(FlankPush);
                    SolvedVelocity = (SolvedVelocity + FlankPush).GetClampedToMaxSize(MaxSpeed);
                }
            }
            // 把上次的速度也算进来 避免相邻两帧采样方向差得太大
            if (bHadPrevVelocity && !PrevRecommended.IsNearlyZero() && !SolvedVelocity.IsNearlyZero())
            {
                SolvedVelocity = FMath::Lerp(PrevRecommended, SolvedVelocity, VelocitySmoothAlpha).GetClampedToMaxSize(MaxSpeed);
            }
            // 移动处理器还要检查地面和障碍物 这里给出的速度不等于最终速度
            C.RecommendedVelocity = SolvedVelocity;
            C.RecommendedVelocity.Z = 0;
            C.bCrowdConstrained = C.NeighborCount > 0 && C.RecommendedVelocity.SizeSquared() < C.DesiredVelocity.SizeSquared() * 0.25;
        }
    });
}
