#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Movement/BBBMonsterLocomotionProcessor.h"
#include "BBBMonsterStep.h"
#include "BBBMonsterNavigation.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterTraversalFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterSpecialFragment.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehaviorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterCombatFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterNavigationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterAvoidanceFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Movement/BBBMonsterAvoidanceProcessor.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "MassExecutionContext.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "Detour/DetourNavMeshQuery.h"
#include "Engine/World.h"
#include "CollisionShape.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterGroundFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMobilityFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterTargetFragment.h"
#include "BBBMonsterSteering.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"
#include <atomic>
#include "Components/PrimitiveComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"

namespace
{
    TAutoConsoleVariable<int32> MaxChaosGroundPerFrame(TEXT("bbb.Monster.Locomotion.MaxChaosGroundPerFrame"), 24,
        TEXT("单帧主线程 Chaos 地面解算硬上限 超出后自动降级至并行 NavMesh 高度贴地"), ECVF_Default);
    TAutoConsoleVariable<float> MaxWalkOffDropHeight(TEXT("bbb.Monster.Locomotion.MaxWalkOffDropHeight"), 300.0f,
        TEXT("僵尸追击低处目标时允许直接走下悬崖/高台的最大落差高度(cm)"), ECVF_Default);

    bool HasStaticGround(const FBBBMonsterGroundFragment& Ground, const FVector& Location,
        const FBBBMonsterMovementFragment& Movement)
    {
        const UPrimitiveComponent* Support = Ground.StaticSupport.Get();
        return Support && Support->IsRegistered() && Support->Mobility == EComponentMobility::Static
            && Support->IsQueryCollisionEnabled() && Support->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block
            && Support->GetComponentTransform().Equals(Ground.StaticSupportTransform)
            && Location.Equals(Ground.StaticSupportCenter) && Ground.StaticSupportRadius == Movement.CapsuleRadius
            && Ground.StaticSupportHalfHeight == Movement.CapsuleHalfHeight;
    }
}

UBBBMonsterLocomotionProcessor::UBBBMonsterLocomotionProcessor()
    : MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Movement;
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterAvoidanceProcessor::StaticClass()->GetFName());
    bRequiresGameThreadExecution = true;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Server | EProcessorExecutionFlags::Standalone);
}

EBBBMonsterGait UBBBMonsterLocomotionProcessor::SelectGait(const FBBBMonsterMovementFragment& Movement, const float RemainingDistance, const bool bPatrol)
{
    if (bPatrol)
    {
        return EBBBMonsterGait::Walk;
    }
    if (Movement.MaxGait == EBBBMonsterGait::Walk)
    {
        return Movement.bWalkerRunning ? EBBBMonsterGait::Run : EBBBMonsterGait::Walk;
    }
    if (Movement.MaxGait == EBBBMonsterGait::Sprint && (Movement.Gait == EBBBMonsterGait::Sprint || RemainingDistance >= Movement.SprintDistance))
    {
        return EBBBMonsterGait::Sprint;
    }
    return EBBBMonsterGait::Run;
}

float UBBBMonsterLocomotionProcessor::CalculateSpeed(const FBBBMonsterMovementFragment& Movement, const float CurrentSpeed, const float TargetSpeed, const float RemainingDistance, const float DeltaSeconds)
{
    if (DeltaSeconds <= 0.0f || RemainingDistance <= 0.0f)
    {
        return 0.0f;
    }
    const float DesiredSpeed = FMath::Min(TargetSpeed, Movement.SprintSpeed);
    const float Rate = DesiredSpeed > CurrentSpeed ? Movement.Acceleration : Movement.Deceleration;
    const float Speed = FMath::FInterpConstantTo(CurrentSpeed, DesiredSpeed, DeltaSeconds, Rate);
    return FMath::Clamp(Speed, 0.0f, Movement.SprintSpeed);
}

FQuat UBBBMonsterLocomotionProcessor::CalculateFacing(const FQuat& CurrentRotation, const FVector& HorizontalDelta,
    const FVector& Velocity, const float DeltaSeconds, const float DegreesPerSecond)
{
    if (!ensureMsgf(!CurrentRotation.ContainsNaN() && !HorizontalDelta.ContainsNaN() && !Velocity.ContainsNaN() &&
        FMath::IsFinite(DeltaSeconds) && DeltaSeconds >= 0.0f, TEXT("[UBBBM]Facing requires finite current motion")))
    {
        return CurrentRotation;
    }

    const FVector HorizontalVelocity(Velocity.X, Velocity.Y, 0.0f);
    if (DeltaSeconds <= SMALL_NUMBER || HorizontalDelta.IsNearlyZero() ||
        HorizontalVelocity.SizeSquared() <= FMath::Square(10.0f) ||
        FVector::DotProduct(HorizontalDelta, HorizontalVelocity) <= 0.0f)
    {
        return CurrentRotation;
    }

    return TurnTowards(CurrentRotation, HorizontalDelta, DeltaSeconds, DegreesPerSecond);
}

FQuat UBBBMonsterLocomotionProcessor::TurnTowards(const FQuat& Current, const FVector& Direction, const float DeltaSeconds, const float DegreesPerSecond)
{
    if (!ensureMsgf(!Current.ContainsNaN() && !Direction.ContainsNaN() && FMath::IsFinite(DeltaSeconds)
        && FMath::IsFinite(DegreesPerSecond) && DegreesPerSecond > 0.0f, TEXT("[UBBBM]Turn requires finite direction and rate")))
    {
        return Current;
    }
    if (Direction.IsNearlyZero() || DeltaSeconds <= 0.0f)
    {
        return Current;
    }
    const float CurrentYaw = Current.Rotator().Yaw;
    const float TargetYaw = Direction.Rotation().Yaw;
    const float DeltaYaw = FMath::Clamp(FMath::FindDeltaAngleDegrees(CurrentYaw, TargetYaw),
        -DegreesPerSecond * DeltaSeconds, DegreesPerSecond * DeltaSeconds);
    return FRotator(0.0f, CurrentYaw + DeltaYaw, 0.0f).Quaternion();
}

void UBBBMonsterLocomotionProcessor::SolveGroundMotion(UWorld& World, const FBBBMonsterMovementFragment& Movement,
    FBBBMonsterGroundFragment& Ground, FVector& Location, FVector& Velocity,
    const FVector& HorizontalDelta, const float DeltaSeconds, const double SupportCheckInterval, const bool bDead,
    const bool bTryStaticShortcut)
{
    Ground.RequestedDistance = 0.0f;
    Ground.MovedDistance = 0.0f;
    if (!ensureMsgf(FMath::IsFinite(DeltaSeconds) && DeltaSeconds >= 0.0f && !Location.ContainsNaN() &&
        !Velocity.ContainsNaN() && !HorizontalDelta.ContainsNaN() && Movement.CapsuleRadius > 0.0f &&
        Movement.CapsuleHalfHeight >= Movement.CapsuleRadius && Movement.WalkableFloorZ > 0.0f,
        TEXT("[UBBBM]Ground solver requires finite motion and a valid capsule")))
    {
        return;
    }
    if (DeltaSeconds <= SMALL_NUMBER)
    {
        return;
    }

    constexpr float Skin = 0.5f;
    constexpr float SupportDistance = 3.0f;
    const FCollisionShape Capsule = FCollisionShape::MakeCapsule(Movement.CapsuleRadius, Movement.CapsuleHalfHeight);
    const float SupportShrink = FMath::Min(Skin, Movement.CapsuleRadius * 0.1f);
    const FCollisionShape SupportCapsule = FCollisionShape::MakeCapsule(Movement.CapsuleRadius - SupportShrink, Movement.CapsuleHalfHeight - SupportShrink);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBMonsterGround), false);
    const auto Sweep = [&World, &Capsule, &Params](const FVector& Start, const FVector& End, FHitResult& Hit)
    {
        return World.SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Pawn, Capsule, Params);
    };
    const auto Walkable = [&Movement](const FHitResult& Hit)
    {
        return Hit.IsValidBlockingHit() && Hit.ImpactNormal.Z >= Movement.WalkableFloorZ;
    };
    const auto FindSupport = [&World, &Movement, &SupportCapsule, &Params, &Walkable, SupportShrink](
        FVector& Center, const float Distance, FVector& Normal, UPrimitiveComponent** Support = nullptr)
    {
        FHitResult Floor;
        // 支撑查询略缩胶囊 避免贴墙的零时刻侧面命中遮住脚下地面
        if (World.SweepSingleByChannel(Floor, Center + FVector::UpVector * Skin,
            Center - FVector::UpVector * (Distance + SupportShrink), FQuat::Identity, ECC_Pawn, SupportCapsule, Params) &&
            Walkable(Floor) && Floor.Normal.Z > KINDA_SMALL_NUMBER)
        {
            FHitResult CenterFloor;
            if (Floor.ImpactNormal.Z > 0.99f &&
                Floor.ImpactPoint.Z > Center.Z - Movement.CapsuleHalfHeight + Movement.MaxStepHeight + Skin &&
                World.LineTraceSingleByChannel(CenterFloor, Center,
                Center - FVector::UpVector * (Movement.CapsuleHalfHeight + Distance + Movement.MaxStepHeight), ECC_Pawn, Params) &&
                Walkable(CenterFloor) && CenterFloor.ImpactNormal.Z > 0.99f &&
                Floor.ImpactPoint.Z > CenterFloor.ImpactPoint.Z + Movement.MaxStepHeight + Skin)
            {
                Center.Z = CenterFloor.ImpactPoint.Z + Movement.CapsuleHalfHeight + Skin;
                Normal = CenterFloor.ImpactNormal;
                if (Support)
                {
                    *Support = CenterFloor.GetComponent();
                }
                return true;
            }
            Center.Z = Floor.Location.Z + Skin + SupportShrink / Floor.Normal.Z;
            Normal = Floor.ImpactNormal;
            if (Support)
            {
                *Support = Floor.GetComponent();
            }
            return true;
        }
        return false;
    };

    const bool bStationary = Ground.bGrounded && Velocity.Z == 0.0f && HorizontalDelta.IsNearlyZero();
    const bool bMoving = !bDead && !HorizontalDelta.IsNearlyZero();
    const double Now = World.GetTimeSeconds();
    const auto RememberStaticSupport = [&](UPrimitiveComponent* Support, const bool bFromMovement)
    {
        if (!Support || Support->Mobility != EComponentMobility::Static)
        {
            return;
        }
        Ground.StaticSupport = Support;
        Ground.StaticSupportCenter = Location;
        Ground.StaticSupportTransform = Support->GetComponentTransform();
        Ground.StaticSupportRadius = Movement.CapsuleRadius;
        Ground.StaticSupportHalfHeight = Movement.CapsuleHalfHeight;
        Ground.bStaticSupportFromMovement = bFromMovement;
        Ground.NextSupportCheckTime = Now + SupportCheckInterval;
    };
    const bool bCanReuseStationary = bStationary && Velocity.IsNearlyZero() && (bDead || SupportCheckInterval > 0.0)
        && (bDead || (!Ground.bStaticSupportFromMovement && Now < Ground.NextSupportCheckTime));
    const bool bCanReuseMoving = bMoving && Ground.bGrounded && Velocity.Z == 0.0f && Ground.bStaticSupportFromMovement;
    const bool bCanReuseSupport = (bCanReuseStationary || bCanReuseMoving) && HasStaticGround(Ground, Location, Movement);
    if (bDead && bCanReuseSupport)
    {
        Ground.UnsimulatedSeconds = 0.0f;
        return;
    }
    if (bTryStaticShortcut && bCanReuseMoving && bCanReuseSupport && Ground.UnsimulatedSeconds <= SMALL_NUMBER
        && Ground.SupportNormal.Z > 0.99 && HorizontalDelta.SizeSquared2D() <= FMath::Square(Movement.CapsuleRadius))
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(BBBMonsterFlatGroundSweep);
        FVector End = Location + HorizontalDelta;
        End.Z -= FVector::DotProduct(HorizontalDelta, Ground.SupportNormal) / Ground.SupportNormal.Z;
        FHitResult Obstacle;
        UPrimitiveComponent* Landing = nullptr;
        FVector Normal;
        if (!Sweep(Location, End, Obstacle) && FindSupport(End, SupportDistance, Normal, &Landing)
            && Landing == Ground.StaticSupport.Get() && Normal.Z > 0.99 && FMath::Abs(End.Z - Location.Z) <= Skin)
        {
            Ground.RequestedDistance = HorizontalDelta.Size2D();
            Ground.MovedDistance = FVector::Dist2D(End, Location);
            Ground.SupportNormal = Normal;
            Velocity = FVector(HorizontalDelta.X, HorizontalDelta.Y, 0) / DeltaSeconds;
            Location = End;
            RememberStaticSupport(Landing, true);
            return;
        }
    }

    // 即使脚下支撑可复用 活体仍检测外物挤入胶囊
    const bool bCheckPenetration = !Ground.bGrounded || Velocity.Z > 0.0f || !HorizontalDelta.IsNearlyZero()
        || World.OverlapBlockingTestByChannel(Location, FQuat::Identity, ECC_Pawn, Capsule, Params);
    if (bCanReuseStationary && bCanReuseSupport && !bCheckPenetration)
    {
        Velocity = FVector::ZeroVector;
        Ground.UnsimulatedSeconds = 0.0f;
        return;
    }

    Ground.StaticSupport.Reset();
    Ground.bStaticSupportFromMovement = false;
    Ground.NextSupportCheckTime = 0.0;
    bool bCorrectedPenetration = false;
    if (bCheckPenetration)
    {
        for (int32 Attempt = 0; Attempt < 4; ++Attempt)
        {
            FHitResult Penetration;
            if (!Sweep(Location, Location, Penetration) || !Penetration.bStartPenetrating)
            {
                break;
            }
            Location += Penetration.Normal * (Penetration.PenetrationDepth + Skin);
            bCorrectedPenetration = true;
        }
    }

    // 静止实体只缓存真实查询命中的静态支撑
    const bool bCheckedStationarySupport = Ground.bGrounded && Velocity.Z <= 0.0f && HorizontalDelta.IsNearlyZero();
    if (bCheckedStationarySupport)
    {
        UPrimitiveComponent* Support = nullptr;
        Ground.bGrounded = FindSupport(Location, SupportDistance, Ground.SupportNormal, &Support);
        if (Ground.bGrounded)
        {
            Velocity = FVector::ZeroVector;
            Ground.UnsimulatedSeconds = 0.0f;
            if (bDead || SupportCheckInterval > 0.0)
            {
                RememberStaticSupport(Support, false);
            }
            return;
        }
    }

    /** 长帧仅保留有限欠账 单轮至多两步 阻断掉帧时的子步扫掠雪崩 */
    constexpr int32 MaximumSteps = 2;
    constexpr float FixedStep = 1.0f / 60.0f;
    const float AvailableSeconds = DeltaSeconds + Ground.UnsimulatedSeconds;
    const float SimulationSeconds = FMath::Min(AvailableSeconds, MaximumSteps * FixedStep);
    Ground.UnsimulatedSeconds = FMath::Clamp(AvailableSeconds - SimulationSeconds, 0.0f, 0.25f);
    const int32 Steps = FMath::Clamp(FMath::CeilToInt(SimulationSeconds / FixedStep), 1, MaximumSteps);
    const float StepSeconds = SimulationSeconds / Steps;
    const FVector BoundedHorizontal = HorizontalDelta * FMath::Min(1.0f, SimulationSeconds / DeltaSeconds);
    Ground.RequestedDistance = BoundedHorizontal.Size2D();
    const FVector HorizontalStep = FVector(BoundedHorizontal.X, BoundedHorizontal.Y, 0.0f) / Steps;
    const FVector FrameStart = Location;
    const bool bReuseFirstSupport = bCanReuseMoving && bCanReuseSupport && !bCorrectedPenetration;
    bool bContinuousGroundMove = bMoving && !bCorrectedPenetration;
    for (int32 Step = 0; Step < Steps; ++Step)
    {
        // 位置与支撑未改变时 沿用上一帧或上一子步的落脚结果；从 NavMesh 贴地切换回 Chaos 时允许 12cm 贴地容差吸收 Recast 体素高度差
        if (Step == 0 && !bCheckedStationarySupport && !bReuseFirstSupport)
        {
            const float InitialSupportDistance = Ground.bGrounded ? FMath::Max(SupportDistance, 12.0f) : SupportDistance;
            Ground.bGrounded = Velocity.Z <= 0.0f && FindSupport(Location, InitialSupportDistance, Ground.SupportNormal);
        }
        const bool bWasGrounded = Ground.bGrounded;
        FVector Delta = HorizontalStep;
        if (bWasGrounded)
        {
            Velocity.Z = 0.0f;
            Delta.Z = -FVector::DotProduct(HorizontalStep, Ground.SupportNormal) / Ground.SupportNormal.Z;
        }
        if (!bWasGrounded)
        {
            Ground.SupportNormal = FVector::UpVector;
            Delta.Z = Velocity.Z * StepSeconds + 0.5f * World.GetGravityZ() * StepSeconds * StepSeconds;
            Velocity.Z += World.GetGravityZ() * StepSeconds;
        }

        const FVector Start = Location;
        FHitResult Hit;
        const bool bBlocked = Sweep(Start, Start + Delta, Hit);
        if (bBlocked)
        {
            UE_LOG(LogTemp, VeryVerbose, TEXT("[BBBMonsterGroundBlock] Actor=%s Component=%s Position=%s Normal=%s Delta=%s Penetrating=%d"),
                *GetPathNameSafe(Hit.GetActor()), *GetPathNameSafe(Hit.GetComponent()), *Start.ToString(),
                *Hit.Normal.ToString(), *Delta.ToString(), Hit.bStartPenetrating);
        }
        Location = bBlocked ? Start + Delta * Hit.Time : Start + Delta;
        bool bStepped = false;
        if (bBlocked && bWasGrounded && !HorizontalStep.IsNearlyZero() && Movement.MaxStepHeight > 0.0f)
        {
            FVector Candidate;
            FVector CandidateNormal;
            if (FBBBMonsterStep::Solve(World, Movement, Start, HorizontalStep, Params, Candidate, CandidateNormal))
            {
                Location = Candidate;
                Ground.SupportNormal = CandidateNormal;
                bStepped = true;
            }
        }

        if (bBlocked && !bStepped && !Hit.bStartPenetrating)
        {
            // 接触留缝不能超过已经向表面行进的距离 避免低速贴墙时被反复推回
            const float ApproachDistance = FMath::Max(0.0f, -FVector::DotProduct(Delta * Hit.Time, Hit.Normal));
            Location += Hit.Normal * FMath::Min(Skin, ApproachDistance);
            FVector Remainder = FVector::VectorPlaneProject(Delta * (1.0f - Hit.Time), Hit.Normal);
            if (!Walkable(Hit) || (bWasGrounded && Hit.ImpactPoint.Z > Start.Z - Movement.CapsuleHalfHeight + Movement.MaxStepHeight + Skin))
            {
                Remainder.Z = FMath::Min(Remainder.Z, 0.0);
            }
            FHitResult SlideHit;
            const bool bSlideBlocked = Sweep(Location, Location + Remainder, SlideHit);
            Location += Remainder * (bSlideBlocked ? SlideHit.Time : 1.0f);
            if (Walkable(Hit) && Velocity.Z <= 0.0f)
            {
                Velocity.Z = 0.0f;
            }
            if (Hit.Normal.Z < -KINDA_SMALL_NUMBER && Velocity.Z > 0.0f)
            {
                Velocity.Z = 0.0f;
            }
        }

        const float SnapDistance = bWasGrounded ? Movement.MaxStepHeight + SupportDistance : SupportDistance;
        UPrimitiveComponent* LandingSupport = nullptr;
        bContinuousGroundMove = bContinuousGroundMove && bWasGrounded && !bBlocked && !HorizontalStep.IsNearlyZero();
        const bool bRecordLanding = bContinuousGroundMove && Step == Steps - 1;
        Ground.bGrounded = Velocity.Z <= 0.0f && FindSupport(Location, SnapDistance, Ground.SupportNormal,
            bRecordLanding ? &LandingSupport : nullptr);
        bContinuousGroundMove = bContinuousGroundMove && Ground.bGrounded
            && Ground.SupportNormal.Z > 0.99f && FMath::Abs(Location.Z - Start.Z) <= Skin;
        if (Ground.bGrounded)
        {
            Velocity.Z = 0.0f;
            // 只复用平缓路面上的连续落脚 台阶与跌落后仍完整找地
            if (bRecordLanding && bContinuousGroundMove)
            {
                RememberStaticSupport(LandingSupport, true);
            }
        }
        if (!Ground.bGrounded)
        {
            Ground.SupportNormal = FVector::UpVector;
        }
    }
    Ground.MovedDistance = FVector::Dist2D(Location, FrameStart);
    Velocity.X = (Location.X - FrameStart.X) / SimulationSeconds;
    Velocity.Y = (Location.Y - FrameStart.Y) / SimulationSeconds;
}

void UBBBMonsterLocomotionProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    MonsterQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterMovementFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterTraversalFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterGroundFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterMobilityFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterNavigationFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterAvoidanceFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterBehaviorFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterCombatFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddRequirement<FBBBMonsterTargetFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterSpecialFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
}

void UBBBMonsterLocomotionProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(BBBMonsterLocomotion);
    UWorld* World = Context.GetWorld();
    FBBBMonsterProfileScope ProfileScope(World, EBBBMonsterProfileSlot::Locomotion);
    const float DeltaSeconds = Context.GetDeltaTimeSeconds();
    if (!ensureMsgf(World && FMath::IsFinite(DeltaSeconds) && DeltaSeconds >= 0.0f, TEXT("[UBBBM]Locomotion requires a world and valid time step")))
    {
        return;
    }
    TArray<FVector, TInlineAllocator<16>> LocalPlayerLocations;
    const auto* SnapshotSubsystem = World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>();
    const TArray<FVector, TInlineAllocator<16>>* PlayerLocationsPtr = nullptr;
    if (SnapshotSubsystem && SnapshotSubsystem->GetSnapshot().bValid)
    {
        PlayerLocationsPtr = &SnapshotSubsystem->GetSnapshot().PlayerLocations;
    }
    else
    {
        for (auto It = World->GetPlayerControllerIterator(); It; ++It)
        {
            const APawn* Pawn = It->IsValid() ? It->Get()->GetPawn() : nullptr;
            if (IsValid(Pawn) && Pawn->CanBeDamaged())
            {
                LocalPlayerLocations.Add(Pawn->GetActorLocation());
            }
        }
        PlayerLocationsPtr = &LocalPlayerLocations;
    }
    const auto& PlayerLocations = *PlayerLocationsPtr;
    const float Now = World->GetTimeSeconds();
    auto* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
    const auto* NavData = NavigationSystem
        ? Cast<ARecastNavMesh>(NavigationSystem->GetDefaultNavDataInstance(FNavigationSystem::DontCreate)) : nullptr;
    const dtNavMesh* NavMesh = NavData ? NavData->GetRecastMesh() : nullptr;
    struct FGroundMove
    {
        FBBBMonsterMovementFragment Geometry;
        FVector Location;
        FVector HorizontalDelta;
        FVector DesiredFeet;
        double NearestPlayerDistSq;
        float MovementSeconds;
        double SupportCheckInterval;
        bool bGroundedBefore;
        bool bStationaryCorpse;
        bool bBatchGround;
        bool bMayMove;
        bool bConstrain;
        bool bNavMeshGroundOnly;
        bool bCanFallbackNavMesh;
        bool bWasNavMeshGround;
        bool bDroppingOff;
        bool bSeparationSlide;
        bool bSolvedParallel;
    };
    TArray<FGroundMove> GroundMoves;
    const int32 MatchingEntities = MonsterQuery.GetNumMatchingEntities();
    GroundMoves.Reserve(MatchingEntities);
    const uint32 FrameIndex = (SnapshotSubsystem && SnapshotSubsystem->GetSnapshot().bValid)
        ? SnapshotSubsystem->GetSnapshot().FrameIndex : static_cast<uint32>(GFrameCounter);
    if (!EntityToMoveSlot.IsEmpty())
    {
        FMemory::Memset(EntityToMoveSlot.GetData(), 0xFF, EntityToMoveSlot.Num() * sizeof(int32));
    }

    const float MaxDropHeight = FMath::Max(50.0f, MaxWalkOffDropHeight.GetValueOnGameThread());
    int32 DropOffTraceBudget = 8;
    // 先把本轮需要移动的实体和地面查询条件整理好 再分配计算量
    MonsterQuery.ForEachEntityChunk(Context,
        [World, DeltaSeconds, Now, FrameIndex, MaxDropHeight, &DropOffTraceBudget, &PlayerLocations, &GroundMoves, &EntityToMoveSlot = this->EntityToMoveSlot, NavData, NavMesh](FMassExecutionContext& Chunk)
    {
        auto Transforms = Chunk.GetMutableFragmentView<FTransformFragment>();
        auto Velocities = Chunk.GetMutableFragmentView<FMassVelocityFragment>();
        auto Movements = Chunk.GetMutableFragmentView<FBBBMonsterMovementFragment>();
        auto Grounds = Chunk.GetMutableFragmentView<FBBBMonsterGroundFragment>();
        const auto Traversals = Chunk.GetFragmentView<FBBBMonsterTraversalFragment>();
        auto Navigation = Chunk.GetMutableFragmentView<FBBBMonsterNavigationFragment>();
        const auto Avoidance = Chunk.GetFragmentView<FBBBMonsterAvoidanceFragment>();
        const auto States = Chunk.GetFragmentView<FBBBMonsterBehaviorFragment>();
        const auto Combats = Chunk.GetFragmentView<FBBBMonsterCombatFragment>();
        const auto Mobility = Chunk.GetFragmentView<FBBBMonsterMobilityFragment>();
        const auto Network = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Targets = Chunk.GetFragmentView<FBBBMonsterTargetFragment>();
        const auto Specials = Chunk.GetFragmentView<FBBBMonsterSpecialFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            auto& Ground = Grounds[Index];
            if (Traversals[Index].Fact.Kind != 0 || (!Specials.IsEmpty() && Specials[Index].Fact.HoldsMovement()))
            {
                Ground.StaticSupport.Reset();
                Ground.bFarFromPlayers = false;
                Ground.bNavMeshGround = false;
                Ground.DeferredMovementSeconds = 0.0f;
                continue;
            }
            FTransform& Transform = Transforms[Index].GetMutableTransform();
            FVector& Velocity = Velocities[Index].Value;
            FBBBMonsterMovementFragment& Movement = Movements[Index];
            FBBBMonsterNavigationFragment& Path = Navigation[Index];
            const bool bPatrol = States[Index].State == EBBBMonsterBehavior::Patrol;
            const bool bChase = States[Index].State == EBBBMonsterBehavior::Chase;
            if (DeltaSeconds <= SMALL_NUMBER)
            {
                continue;
            }
            FVector Location = Transform.GetLocation();
            const auto& Injury = Mobility[Index];
            const auto* Settings = Network[Index].Definition.Get();
            const auto& Target = Targets[Index];
            const bool bDead = States[Index].State == EBBBMonsterBehavior::Dead;
            const bool bPreviouslyGrounded = Ground.bGrounded;
            if (bDead && Ground.bGrounded && Velocity.IsNearlyZero() && !Injury.bCrawling
                && HasStaticGround(Ground, Location, Movement))
            {
                Ground.UnsimulatedSeconds = 0.0f;
                Ground.DeferredMovementSeconds = 0.0f;
                Ground.RequestedDistance = 0.0f;
                Ground.MovedDistance = 0.0f;
                Ground.bNavMeshGround = false;
                continue;
            }

            const float TargetDistance = Target.bHasTarget ? FVector::Distance(Location, Target.TargetLocation) : MAX_flt;
            const bool bCrowdStationary = Velocity.Size2D() < 10.0f
                && Avoidance[Index].bCrowdConstrained;
            FBBBMonsterSteering::UpdateFacingMode(Movement, Target.bHasTarget,
                States[Index].State == EBBBMonsterBehavior::Alert || States[Index].State == EBBBMonsterBehavior::Attack,
                bChase, bCrowdStationary, TargetDistance, Settings ? Settings->AttackRange : 0.0f,
                Movement.CapsuleRadius, Now);
            if (!bChase || !Target.bHasTarget || Injury.bCrawling)
            {
                Movement.bWalkerRunning = false;
            }
            if (bChase && Target.bHasTarget && !Injury.bCrawling && Movement.MaxGait == EBBBMonsterGait::Walk
                && Movement.WalkerRunDistance > 0.0f
                && FVector::DistSquared2D(Location, Target.TargetLocation) <= FMath::Square(Movement.WalkerRunDistance))
            {
                Movement.bWalkerRunning = true;
            }
            FBBBMonsterMovementFragment Geometry = Movement;
            bool bChangingPosture = false;
            if (Injury.bCrawling && Settings)
            {
                const float Progress = FMath::Clamp((Now - Injury.CrawlStartedAt) / Settings->CrawlTransitionDuration, 0.0f, 1.0f);
                Geometry.CapsuleHalfHeight = FMath::Lerp(Movement.CapsuleHalfHeight, Settings->CrawlCapsuleHalfHeight, Progress);
                Geometry.MaxStepHeight = Settings->CrawlMaxStepHeight;
                bChangingPosture = Progress < 1.0f;
            }
            if (Grounds[Index].CapsuleHalfHeight != Geometry.CapsuleHalfHeight)
            {
                if (Grounds[Index].CapsuleHalfHeight > 0.0f && Grounds[Index].bGrounded)
                {
                    Location.Z += Geometry.CapsuleHalfHeight - Grounds[Index].CapsuleHalfHeight;
                }
                Grounds[Index].StaticSupport.Reset();
            }
            Grounds[Index].CapsuleHalfHeight = Geometry.CapsuleHalfHeight;
            FVector HorizontalDelta = FVector::ZeroVector;
            // 地图别处重建导航时 只要当前路线仍可用就沿着它继续走
            const bool bMayMove = NavMesh && Path.NativePath.IsValid()
                && Path.NativePath->GetNavigationDataUsed() == NavData && Path.Corridor.IsValid()
                && !bChangingPosture && !Injury.IsStaggering(Now) && Now >= Injury.HitStopEndsAt
                && (bPatrol || bChase) && Path.bHasPath && !Path.bReachedDestination;
            const bool bAttackWindup = States[Index].State == EBBBMonsterBehavior::Attack
                && !Combats.IsEmpty() && !Combats[Index].bHitAttempted && !bChangingPosture
                && !Injury.IsStaggering(Now) && Now >= Injury.HitStopEndsAt;
            const bool bAttackLunge = bAttackWindup && Ground.bGrounded
                && !Avoidance[Index].RecommendedVelocity.IsNearlyZero();
            const bool bQuiet = !Injury.IsStaggering(Now) && !Injury.IsShocked(Now) && Now >= Injury.HitStopEndsAt;
            const bool bIdle = States[Index].State == EBBBMonsterBehavior::Idle && !Target.bHasTarget
                && bPreviouslyGrounded && Velocity.IsNearlyZero() && !bChangingPosture && bQuiet;

            double NearestPlayerDistSq = TNumericLimits<double>::Max();
            for (const FVector& PlayerLocation : PlayerLocations)
            {
                NearestPlayerDistSq = FMath::Min(NearestPlayerDistSq, FVector::DistSquared(Location, PlayerLocation));
            }

            // 给这帧的边缘探测限制次数 防止一群小怪同时走到台沿时集中查询
            const FVector Feet = Location - FVector::UpVector * Geometry.CapsuleHalfHeight;
            if (!bChase || bDead || !Target.bHasTarget || !bQuiet || bChangingPosture || Injury.bCrawling)
            {
                Ground.DropOffUntil = -1.0f;
                Ground.DropOffDirection = FVector::ZeroVector;
            }
            else if (DropOffTraceBudget > 0 && bPreviouslyGrounded && Now >= Ground.DropOffUntil && Now >= Ground.NextDropOffCheckTime
                && Path.TraversalPoly == 0 && (Specials.IsEmpty() || Specials[Index].Fact.Phase == 0)
                && Target.TargetLocation.Z < Feet.Z - Geometry.MaxStepHeight - 10.0f
                && (PlayerLocations.IsEmpty() || NearestPlayerDistSq <= FMath::Square(3500.0)))
            {
                const bool bNearLedgeEdge = !Path.bHasPath
                    || (Path.bPartialPath && FVector::DistSquared2D(Feet, Path.Destination) <= FMath::Square(180.0f))
                    || Path.BlockedDuration >= 0.25f
                    || (Path.bHasPath && Path.RemainingDistance <= 140.0f);
                if (bNearLedgeEdge)
                {
                    --DropOffTraceBudget;
                    Ground.NextDropOffCheckTime = Now + 0.25f + (Chunk.GetEntity(Index).Index % 5) * 0.03f;
                    const FVector ToTarget2D = (Target.TargetLocation - Location).GetSafeNormal2D();
                    if (!ToTarget2D.IsNearlyZero())
                    {
                        FCollisionQueryParams DropParams(SCENE_QUERY_STAT(BBBMonsterDropOff), false);
                        const float ProbeForwardDist = Geometry.CapsuleRadius + 60.0f;
                        const FVector ChestStart = Location + FVector(0.0, 0.0, 10.0);
                        const FVector ChestEnd = ChestStart + ToTarget2D * ProbeForwardDist;
                        FHitResult WallHit;
                        const bool bWallAhead = World->LineTraceSingleByChannel(WallHit, ChestStart, ChestEnd, ECC_Pawn, DropParams);
                        if (!bWallAhead)
                        {
                            const FVector DropStart(ChestEnd.X, ChestEnd.Y, Feet.Z + 30.0);
                            const FVector DropEnd(ChestEnd.X, ChestEnd.Y, Feet.Z - MaxDropHeight);
                            FHitResult FloorHit;
                            if (World->LineTraceSingleByChannel(FloorHit, DropStart, DropEnd, ECC_Pawn, DropParams)
                                && FloorHit.IsValidBlockingHit() && FloorHit.ImpactNormal.Z >= Geometry.WalkableFloorZ)
                            {
                                const float DropDepth = static_cast<float>(Feet.Z - FloorHit.ImpactPoint.Z);
                                if (DropDepth > Geometry.MaxStepHeight + 5.0f && DropDepth <= MaxDropHeight
                                    && FloorHit.ImpactPoint.Z >= Target.TargetLocation.Z - 260.0)
                                {
                                    Ground.DropOffUntil = Now + 0.9f;
                                    Ground.DropOffDirection = ToTarget2D;
                                }
                            }
                        }
                    }
                }
            }
            const bool bDroppingOff = !bDead && bChase && !bChangingPosture && bQuiet
                && Now < Ground.DropOffUntil && !Ground.DropOffDirection.IsNearlyZero();
            const bool bSeparationSlide = !PlayerLocations.IsEmpty() && NearestPlayerDistSq <= FMath::Square(1000.0)
                && !bMayMove && !bAttackLunge && !bDroppingOff && bPreviouslyGrounded
                && !bDead && States[Index].State != EBBBMonsterBehavior::Attack && !bChangingPosture && bQuiet
                && Avoidance[Index].SeparationVelocity.SizeSquared2D() > FMath::Square(6.0f);

            // 较远的小怪优先用导航面高度 进出两种处理范围的距离分开 避免来回切换
            const bool bWasNavMeshGround = Ground.bNavMeshGround;
            const double NavGroundRadius = bWasNavMeshGround ? 400.0 : 500.0;
            // 没有存活玩家时也能用导航面 不必把所有小怪都交给游戏线程逐一查地
            const bool bBeyondNavRadius = PlayerLocations.IsEmpty() || NearestPlayerDistSq > FMath::Square(NavGroundRadius);
            const bool bBeyondStationaryChaosRadius = PlayerLocations.IsEmpty() || NearestPlayerDistSq > FMath::Square(600.0);
            const auto Entity = Chunk.GetEntity(Index);
            // 站在地面上没有移动时按距离减少支撑检查
            const bool bStaggerCloseStationary = !bBeyondStationaryChaosRadius
                && ((static_cast<uint32>(Entity.Index) + FrameIndex) % 6u) != 0u;
            if (!bAttackLunge && !bMayMove && !bDroppingOff && !bSeparationSlide && !bChangingPosture && bPreviouslyGrounded
                && (bBeyondStationaryChaosRadius || bStaggerCloseStationary))
            {
                Velocity = FVector::ZeroVector;
                Ground.DeferredMovementSeconds = 0.0f;
                Ground.UnsimulatedSeconds = 0.0f;
                Ground.RequestedDistance = 0.0f;
                Ground.MovedDistance = 0.0f;
                Ground.UnsupportedSince = -1.0f;
                Ground.bNavMeshGround = bBeyondStationaryChaosRadius;
                Ground.bFarFromPlayers = bBeyondStationaryChaosRadius;
                if (!bDead && (States[Index].State != EBBBMonsterBehavior::Attack || bAttackWindup)
                    && !Injury.IsStaggering(Now) && !Injury.IsShocked(Now)
                    && Settings && (bAttackWindup || Movement.bFacingTarget) && Target.bHasTarget)
                {
                    const FVector FacingDirection = (Target.TargetLocation - Location).GetSafeNormal2D();
                    if (!FacingDirection.IsNearlyZero())
                    {
                        const float CurrentYaw = Transform.Rotator().Yaw;
                        const float TargetYaw = FacingDirection.Rotation().Yaw;
                        if (FMath::Abs(FMath::FindDeltaAngleDegrees(CurrentYaw, TargetYaw)) > 1.5f)
                        {
                            const float BaseRate = Injury.bCrawling ? Settings->CrawlTurnRate : Settings->RunTurnRate;
                            const float Rate = bAttackWindup ? BaseRate * 2.4f : (Injury.bCrawling ? Settings->CrawlTurnRate : Settings->WalkTurnRate);
                            Transform.SetRotation(TurnTowards(Transform.GetRotation(), FacingDirection, DeltaSeconds, Rate));
                        }
                    }
                }
                continue;
            }
            const bool bNavMeshEligible = !bDead && !bAttackWindup && !bDroppingOff && !bSeparationSlide && bMayMove && bQuiet && bPreviouslyGrounded
                && !bChangingPosture && Path.Corridor.IsValid() && Path.TraversalPoly == 0
                && !Path.bPartialPath && Path.BlockedDuration < 0.4f && (Specials.IsEmpty() || Specials[Index].Fact.Phase == 0);
            const bool bNavMeshFallbackOnOverflow = !bDead && !bDroppingOff && !bSeparationSlide && bMayMove && bPreviouslyGrounded
                && !bChangingPosture && Path.Corridor.IsValid() && Path.TraversalPoly == 0
                && (Specials.IsEmpty() || Specials[Index].Fact.Phase == 0);
            const bool bNavMeshGroundOnly = bNavMeshEligible && bBeyondNavRadius;
            Ground.bNavMeshGround = bNavMeshGroundOnly;
            Ground.bFarFromPlayers = (bIdle || bNavMeshGroundOnly) && bBeyondNavRadius;

            if (bIdle && !bSeparationSlide && Ground.bFarFromPlayers && !Ground.bStaticSupportFromMovement
                && Now < Ground.NextSupportCheckTime && HasStaticGround(Ground, Location, Geometry))
            {
                Ground.DeferredMovementSeconds = 0.0f;
                Ground.UnsimulatedSeconds = 0.0f;
                Ground.RequestedDistance = 0.0f;
                Ground.MovedDistance = 0.0f;
                continue;
            }
            const bool bBatchGround = !bNavMeshGroundOnly && !bAttackWindup && !bDroppingOff && !bSeparationSlide && bMayMove && bQuiet && bPreviouslyGrounded
                && !Injury.bCrawling && Path.TraversalPoly == 0 && !Path.bPartialPath
                && Ground.SupportNormal.Z >= 0.98f && Ground.bStaticSupportFromMovement
                && HasStaticGround(Ground, Location, Geometry);
            // 每帧都推进位置 避免间隔几帧才移动一次造成跳动
            const float MovementSeconds = DeltaSeconds;
            Ground.DeferredMovementSeconds = 0.0f;
            if (!bMayMove && !bDroppingOff)
            {
                Movement.Gait = EBBBMonsterGait::Walk;
            }
            if ((bMayMove || bDroppingOff) && Grounds[Index].bGrounded)
            {
                Movement.Gait = SelectGait(Movement, Path.RemainingDistance, bPatrol);
            }
            if (bDroppingOff)
            {
                // 走下台沿时允许水平位置越过导航面的边缘 再处理下落
                const float DropSpeed = FMath::Max(Geometry.WalkSpeed, FMath::Min(Geometry.RunSpeed, 260.0f)) * Injury.GetSpeedRatio(Now);
                HorizontalDelta = Ground.DropOffDirection * (DropSpeed * DeltaSeconds);
            }
            else if (bSeparationSlide)
            {
                HorizontalDelta = Avoidance[Index].SeparationVelocity * DeltaSeconds;
            }
            else if (bAttackLunge)
            {
                HorizontalDelta = Avoidance[Index].RecommendedVelocity.GetClampedToMaxSize(Geometry.SprintSpeed) * DeltaSeconds;
            }
            else if (bMayMove && !Grounds[Index].bGrounded)
            {
                HorizontalDelta = FVector(Velocity.X, Velocity.Y, 0.0f) * DeltaSeconds;
                if (Now < Injury.HitStopEndsAt)
                {
                    HorizontalDelta = FVector::ZeroVector;
                }
            }

            const double SupportCheckInterval = bIdle && Ground.bFarFromPlayers
                ? 0.25 + (GetTypeHash(Entity.Index) % 16) * (0.25 / 15.0) : 0.0;
            const bool bConstrain = !bDroppingOff && bMayMove && Ground.bGrounded;
            const FVector DesiredFeet = bConstrain
                ? Location - FVector::UpVector * Geometry.CapsuleHalfHeight
                    + Avoidance[Index].RecommendedVelocity * MovementSeconds
                : FVector::ZeroVector;
            const int32 MoveSlot = GroundMoves.Add({Geometry, Location, HorizontalDelta, DesiredFeet,
                NearestPlayerDistSq, MovementSeconds, SupportCheckInterval, bPreviouslyGrounded, bDead && !bChangingPosture,
                bBatchGround, bMayMove, bConstrain, bNavMeshGroundOnly, bNavMeshFallbackOnOverflow && bConstrain,
                bWasNavMeshGround, bDroppingOff, bSeparationSlide, false});
            if (Entity.Index >= EntityToMoveSlot.Num())
            {
                const int32 OldNum = EntityToMoveSlot.Num();
                EntityToMoveSlot.SetNumUninitialized(Entity.Index + 64);
                FMemory::Memset(EntityToMoveSlot.GetData() + OldNum, 0xFF, (EntityToMoveSlot.Num() - OldNum) * sizeof(int32));
            }
            EntityToMoveSlot[Entity.Index] = MoveSlot;
        }
    });

    if (GroundMoves.IsEmpty())
    {
        return;
    }

    // 游戏线程这一帧能做的地面查询有限 先把需要精确检查的对象挑出来
    const int32 ChaosCap = FMath::Max(4, MaxChaosGroundPerFrame.GetValueOnGameThread());
    {
        int32 MandatoryChaosCount = 0;
        TArray<int32> FallbackableChaosIndices;
        TArray<int32> StationaryOverflowIndices;
        for (int32 MoveIdx = 0; MoveIdx < GroundMoves.Num(); ++MoveIdx)
        {
            const auto& Move = GroundMoves[MoveIdx];
            if (Move.bNavMeshGroundOnly)
            {
                continue;
            }
            if (Move.bCanFallbackNavMesh)
            {
                FallbackableChaosIndices.Add(MoveIdx);
            }
            else if ((!Move.bConstrain && Move.bGroundedBefore && Move.HorizontalDelta.IsNearlyZero())
                || Move.bSeparationSlide)
            {
                StationaryOverflowIndices.Add(MoveIdx);
            }
            else
            {
                ++MandatoryChaosCount;
            }
        }
        int32 RemainingCap = FMath::Max(0, ChaosCap - MandatoryChaosCount);
        if (FallbackableChaosIndices.Num() > RemainingCap)
        {
            // 上一帧已经在做物理检查的对象稍微优先 距离接近时不用每帧互换
            FallbackableChaosIndices.Sort([&GroundMoves](const int32 A, const int32 B)
            {
                const double ScoreA = GroundMoves[A].NearestPlayerDistSq - (GroundMoves[A].bWasNavMeshGround ? 0.0 : FMath::Square(150.0));
                const double ScoreB = GroundMoves[B].NearestPlayerDistSq - (GroundMoves[B].bWasNavMeshGround ? 0.0 : FMath::Square(150.0));
                return ScoreA < ScoreB;
            });
            for (int32 K = RemainingCap; K < FallbackableChaosIndices.Num(); ++K)
            {
                auto& OverflowMove = GroundMoves[FallbackableChaosIndices[K]];
                OverflowMove.bNavMeshGroundOnly = true;
                OverflowMove.bBatchGround = false;
            }
            RemainingCap = 0;
        }
        else
        {
            RemainingCap -= FallbackableChaosIndices.Num();
        }
        if (StationaryOverflowIndices.Num() > RemainingCap)
        {
            StationaryOverflowIndices.Sort([&GroundMoves](const int32 A, const int32 B)
            {
                return GroundMoves[A].NearestPlayerDistSq < GroundMoves[B].NearestPlayerDistSq;
            });
            for (int32 K = RemainingCap; K < StationaryOverflowIndices.Num(); ++K)
            {
                GroundMoves[StationaryOverflowIndices[K]].bSolvedParallel = true;
            }
        }
    }

    const TConstArrayView<int32> ReadEntityToMoveSlot = EntityToMoveSlot;
    std::atomic<int32> RemainingGameThreadMoves{0};
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(BBBMonsterLocomotionConstrain);
        // 处理器本身在游戏线程 这一段把不同 Chunk 的计算分开做 等它们结束再继续
        MonsterQuery.ParallelForEachEntityChunk(Context, [ReadEntityToMoveSlot, &GroundMoves, &RemainingGameThreadMoves, NavMesh, Now](FMassExecutionContext& Chunk)
        {
            auto Transforms = Chunk.GetMutableFragmentView<FTransformFragment>();
            auto Velocities = Chunk.GetMutableFragmentView<FMassVelocityFragment>();
            auto Grounds = Chunk.GetMutableFragmentView<FBBBMonsterGroundFragment>();
            auto Paths = Chunk.GetMutableFragmentView<FBBBMonsterNavigationFragment>();
            const auto Movements = Chunk.GetFragmentView<FBBBMonsterMovementFragment>();
            const auto Avoidance = Chunk.GetFragmentView<FBBBMonsterAvoidanceFragment>();
            const auto States = Chunk.GetFragmentView<FBBBMonsterBehaviorFragment>();
            const auto Mobility = Chunk.GetFragmentView<FBBBMonsterMobilityFragment>();
            const auto Network = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
            const auto Targets = Chunk.GetFragmentView<FBBBMonsterTargetFragment>();
            dtNavMeshQuery Query;
            bool bQueryReady = false;
            int32 LocalRemaining = 0;
            for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
            {
                const int32 EntIdx = Chunk.GetEntity(Index).Index;
                const int32 MoveSlot = ReadEntityToMoveSlot.IsValidIndex(EntIdx) ? ReadEntityToMoveSlot[EntIdx] : INDEX_NONE;
                if (MoveSlot == INDEX_NONE)
                {
                    continue;
                }
                auto& Move = GroundMoves[MoveSlot];
                if (Move.bSolvedParallel)
                {
                    continue;
                }
                if (!Move.bConstrain)
                {
                    ++LocalRemaining;
                    continue;
                }
                if (NavMesh && !bQueryReady)
                {
                    bQueryReady = !dtStatusFailed(Query.init(NavMesh, 64));
                }
                if (!bQueryReady)
                {
                    ++LocalRemaining;
                    continue;
                }
                bool bHasPolyHeight = false;
                const FVector ConstrainedFeet = Move.bNavMeshGroundOnly
                    ? FBBBMonsterNavigation::ConstrainWithHeight(Paths[Index], Move.DesiredFeet, &Query, bHasPolyHeight)
                    : FBBBMonsterNavigation::Constrain(Paths[Index], Move.DesiredFeet, &Query);
                Move.HorizontalDelta = FVector(ConstrainedFeet.X - Move.Location.X, ConstrainedFeet.Y - Move.Location.Y, 0);
                const float MaxDelta = Move.Geometry.SprintSpeed * Move.MovementSeconds + 1;
                Move.HorizontalDelta = Move.HorizontalDelta.GetClampedToMaxSize(MaxDelta);
                // 保留最低 35% 转向行进速度下限，防止急转弯或拐角避障时对齐度跌零导致原地卡死
                const float RawAlignment = FVector::DotProduct(
                    Transforms[Index].GetTransform().GetRotation().GetForwardVector().GetSafeNormal2D(),
                    Move.HorizontalDelta.GetSafeNormal2D());
                const float AlignmentFactor = FMath::Lerp(0.35f, 1.0f, FMath::Clamp(RawAlignment, 0.0f, 1.0f));
                Move.HorizontalDelta *= AlignmentFactor;

                if (Move.bNavMeshGroundOnly && bHasPolyHeight)
                {
                    FVector FinalFeet(Move.Location.X + Move.HorizontalDelta.X, Move.Location.Y + Move.HorizontalDelta.Y, ConstrainedFeet.Z);
                    bool bFinalHeight = false;
                    if (AlignmentFactor < 0.92f)
                    {
                        FinalFeet = FBBBMonsterNavigation::ConstrainWithHeight(Paths[Index], FinalFeet, &Query, bFinalHeight);
                    }
                    else
                    {
                        bFinalHeight = true;
                    }
                    if (bFinalHeight && !FinalFeet.ContainsNaN())
                    {
                        constexpr float Skin = 0.5f;
                        const float SafeDt = FMath::Max(Move.MovementSeconds, SMALL_NUMBER);
                        const double TargetZ = FinalFeet.Z + Move.Geometry.CapsuleHalfHeight + Skin;
                        const double SmoothZ = FMath::Abs(TargetZ - Move.Location.Z) < Move.Geometry.MaxStepHeight
                            ? FMath::FInterpTo(Move.Location.Z, TargetZ, static_cast<double>(SafeDt), 18.0)
                            : TargetZ;
                        const FVector NewLocation(FinalFeet.X, FinalFeet.Y, SmoothZ);
                        auto& Transform = Transforms[Index].GetMutableTransform();
                        auto& Velocity = Velocities[Index].Value;
                        auto& Ground = Grounds[Index];
                        auto& Path = Paths[Index];
                        const float Moved2D = FVector::Dist2D(NewLocation, Move.Location);
                        Ground.RequestedDistance = Move.HorizontalDelta.Size2D();
                        Ground.MovedDistance = Moved2D;
                        Ground.bGrounded = true;
                        Ground.SupportNormal = FVector::UpVector;
                        Ground.UnsupportedSince = -1.0f;
                        Ground.UnsimulatedSeconds = 0.0f;
                        Ground.StaticSupport.Reset();
                        Ground.bStaticSupportFromMovement = false;
                        Velocity = FVector((NewLocation.X - Move.Location.X) / SafeDt,
                            (NewLocation.Y - Move.Location.Y) / SafeDt, 0.0f);
                        // 这里写回的是经过导航面约束的位置 后面还有需要物理检查的移动
                        Transform.SetLocation(NewLocation);
                        FBBBMonsterNavigation::Feedback(Path, FinalFeet, &Query);

                        const auto& Movement = Movements[Index];
                        const auto& Injury = Mobility[Index];
                        const auto* Settings = Network[Index].Definition.Get();
                        FVector FacingDirection = Avoidance[Index].RecommendedVelocity.GetSafeNormal2D();
                        if (Movement.bFacingTarget && Avoidance[Index].RecommendedVelocity.SizeSquared2D() <= FMath::Square(10.0f))
                        {
                            FacingDirection = (Targets[Index].TargetLocation - NewLocation).GetSafeNormal2D();
                        }
                        if (States[Index].State != EBBBMonsterBehavior::Attack && States[Index].State != EBBBMonsterBehavior::Dead
                            && !Injury.IsStaggering(Now) && !Injury.IsShocked(Now) && Settings && !FacingDirection.IsNearlyZero())
                        {
                            const float Rate = Injury.bCrawling ? Settings->CrawlTurnRate
                                : Movement.Gait == EBBBMonsterGait::Walk ? Settings->WalkTurnRate : Settings->RunTurnRate;
                            Transform.SetRotation(Movement.bFacingTarget || Velocity.Size2D() <= 10.0f
                                ? TurnTowards(Transform.GetRotation(), FacingDirection, Move.MovementSeconds, Rate)
                                : CalculateFacing(Transform.GetRotation(), FacingDirection, Velocity, Move.MovementSeconds, Rate));
                        }
                        Move.bSolvedParallel = true;
                        continue;
                    }
                }
                ++LocalRemaining;
            }
            if (LocalRemaining > 0)
            {
                RemainingGameThreadMoves.fetch_add(LocalRemaining, std::memory_order_relaxed);
            }
        });
    }

    if (UBBBMonsterFrameSnapshotSubsystem::IsProfilingEnabled())
    {
        if (auto* Prof = World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>())
        {
            const int32 ChaosCount = RemainingGameThreadMoves.load(std::memory_order_relaxed);
            const int32 NavGndCount = FMath::Max(0, GroundMoves.Num() - ChaosCount);
            Prof->RecordCounters(-1, -1, 0, 0, -1, ChaosCount, NavGndCount, 0, 0, 0);
        }
    }

    if (RemainingGameThreadMoves.load(std::memory_order_relaxed) == 0)
    {
        return;
    }

    TRACE_CPUPROFILER_EVENT_SCOPE(BBBMonsterLocomotionGround);
    dtNavMeshQuery FeedbackQuery;
    const bool bFeedbackReady = NavMesh && !dtStatusFailed(FeedbackQuery.init(NavMesh, 64));
    // 再处理留给游戏线程的移动 把实际走到的位置反馈给导航
    MonsterQuery.ForEachEntityChunk(Context,
        [World, Now, ReadEntityToMoveSlot, &GroundMoves, &FeedbackQuery, bFeedbackReady, NavData](FMassExecutionContext& Chunk)
    {
        auto Transforms = Chunk.GetMutableFragmentView<FTransformFragment>();
        auto Velocities = Chunk.GetMutableFragmentView<FMassVelocityFragment>();
        const auto Movements = Chunk.GetFragmentView<FBBBMonsterMovementFragment>();
        auto Grounds = Chunk.GetMutableFragmentView<FBBBMonsterGroundFragment>();
        auto Paths = Chunk.GetMutableFragmentView<FBBBMonsterNavigationFragment>();
        const auto Avoidance = Chunk.GetFragmentView<FBBBMonsterAvoidanceFragment>();
        const auto States = Chunk.GetFragmentView<FBBBMonsterBehaviorFragment>();
        const auto Combats = Chunk.GetFragmentView<FBBBMonsterCombatFragment>();
        const auto Mobility = Chunk.GetFragmentView<FBBBMonsterMobilityFragment>();
        const auto Network = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Targets = Chunk.GetFragmentView<FBBBMonsterTargetFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            const int32 EntIdx = Chunk.GetEntity(Index).Index;
            const int32 MoveSlot = ReadEntityToMoveSlot.IsValidIndex(EntIdx) ? ReadEntityToMoveSlot[EntIdx] : INDEX_NONE;
            if (MoveSlot == INDEX_NONE)
            {
                continue;
            }
            const auto& Move = GroundMoves[MoveSlot];
            if (Move.bSolvedParallel)
            {
                continue;
            }
            const auto& Geometry = Move.Geometry;
            const auto& Movement = Movements[Index];
            auto& Path = Paths[Index];
            auto& Transform = Transforms[Index].GetMutableTransform();
            auto& Velocity = Velocities[Index].Value;
            const auto& Injury = Mobility[Index];
            const auto& Target = Targets[Index];
            const auto* Settings = Network[Index].Definition.Get();
            const bool bPreviouslyGrounded = Move.bGroundedBefore;
            const bool bMayMove = Move.bMayMove;
            const float MovementSeconds = Move.MovementSeconds;
            FVector Location = Move.Location;
            SolveGroundMotion(*World, Geometry, Grounds[Index], Location, Velocity, Move.HorizontalDelta,
                MovementSeconds, Move.SupportCheckInterval, Move.bStationaryCorpse, Move.bBatchGround);
            if (!ensureMsgf(!Location.ContainsNaN() && !Velocity.ContainsNaN(), TEXT("[UBBBM]Ground solver produced invalid motion")))
            {
                continue;
            }
            const bool bLocationChanged = !Transform.GetLocation().Equals(Location, 0.01);
            Transform.SetLocation(Location);
            if (Grounds[Index].bGrounded && (bLocationChanged || !bPreviouslyGrounded)
                && bFeedbackReady && Path.NativePath.IsValid()
                && Path.NativePath->GetNavigationDataUsed() == NavData && Path.Corridor.IsValid())
            {
                FBBBMonsterNavigation::Feedback(Path, Location - FVector::UpVector * Geometry.CapsuleHalfHeight,
                    &FeedbackQuery);
            }
            if (Grounds[Index].bGrounded)
            {
                Grounds[Index].UnsupportedSince = -1.0f;
                if (!bPreviouslyGrounded && Move.bDroppingOff)
                {
                    // 落地后清掉走下台沿的标记 重新确认脚下的路线
                    Grounds[Index].DropOffUntil = -1.0f;
                    Grounds[Index].DropOffDirection = FVector::ZeroVector;
                    FBBBMonsterNavigation::Reset(Path);
                    Path.NextPathRefreshTime = Now;
                    Path.ProgressTime = Now;
                    Path.ProgressPosition = Location;
                    Path.BlockedDuration = 0.0f;
                }
            }
            if (!Grounds[Index].bGrounded && Grounds[Index].UnsupportedSince < 0.0f)
            {
                Grounds[Index].UnsupportedSince = Now;
            }
            if (bPreviouslyGrounded != Grounds[Index].bGrounded)
            {
                UE_LOG(LogTemp, Verbose, TEXT("[UBBBM]Ground Entity=%d Supported=%d Z=%.2f VerticalSpeed=%.2f"),
                    Chunk.GetEntity(Index).Index, Grounds[Index].bGrounded, Location.Z, Velocity.Z);
            }
            const bool bAttackWindup = States[Index].State == EBBBMonsterBehavior::Attack
                && !Combats.IsEmpty() && !Combats[Index].bHitAttempted;
            FVector FacingDirection = Move.bDroppingOff
                ? Grounds[Index].DropOffDirection
                : (bMayMove ? Avoidance[Index].RecommendedVelocity.GetSafeNormal2D() : FVector::ZeroVector);
            const bool bAtClimbEntry = Path.TraversalPoly != 0
                && !Path.TraversalExit.IsNearlyZero()
                && FVector::DistSquared2D(Location, Path.TraversalEntry) <= FMath::Square(Movement.CapsuleRadius * 2.5f);
            if (bAtClimbEntry)
            {
                FacingDirection = (Path.TraversalExit - Path.TraversalEntry).GetSafeNormal2D();
            }
            if ((bAttackWindup && Target.bHasTarget) || (Movement.bFacingTarget && !bAtClimbEntry &&
                (!bMayMove || Avoidance[Index].RecommendedVelocity.SizeSquared2D() <= FMath::Square(10.0f))))
            {
                FacingDirection = (Target.TargetLocation - Location).GetSafeNormal2D();
            }
            if ((States[Index].State != EBBBMonsterBehavior::Attack || bAttackWindup) && States[Index].State != EBBBMonsterBehavior::Dead
                && !Injury.IsStaggering(Now) && !Injury.IsShocked(Now) && Settings && !FacingDirection.IsNearlyZero())
            {
                const float BaseRate = Injury.bCrawling ? Settings->CrawlTurnRate
                    : Movement.Gait == EBBBMonsterGait::Walk ? Settings->WalkTurnRate : Settings->RunTurnRate;
                const float Rate = bAttackWindup ? FMath::Max(BaseRate, Settings->RunTurnRate) * 2.4f : BaseRate;
                // 接近攀爬入口和进入攻击动作时各有自己的朝向规则
                Transform.SetRotation(bAttackWindup || bAtClimbEntry || Movement.bFacingTarget || Velocity.Size2D() <= 10.0f
                    ? TurnTowards(Transform.GetRotation(), FacingDirection, MovementSeconds, Rate)
                    : CalculateFacing(Transform.GetRotation(), FacingDirection, Velocity, MovementSeconds, Rate));
            }
        }
    });
}
