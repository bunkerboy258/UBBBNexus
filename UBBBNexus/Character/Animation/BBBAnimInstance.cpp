#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterRecoilState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterWeaponHandlingState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimInstance.h"
#include "Animation/AimOffsetBlendSpace.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBLocomotionAnimSet.h"

namespace
{
float ComputeRelativePlanarAngle(const FVector &PlanarVector, const float ActorYaw)
{
    if (PlanarVector.SizeSquared2D() <= 1.0e-4f)
    {
        return 0.0f;
    }
    const float VectorYaw = FMath::RadiansToDegrees(FMath::Atan2(PlanarVector.Y, PlanarVector.X));
    return FMath::FindDeltaAngleDegrees(ActorYaw, VectorYaw);
}
}

bool UBBBAnimInstance::IsStationaryAim() const
{
    const UBBBAnimInstance* Main = GetBBBMainAnimInstanceThreadSafe();
    return Main->bSourceAiming && Main->bSourceMovingOnGround
        && Main->SourceVelocity.SizeSquared() == 0.0 && Main->SourceMovementInput.SizeSquared() == 0.0;
}

bool UBBBAnimInstance::IsFacingWithinAimCone(const float MaxAngleDegrees) const
{
    const UBBBAnimInstance* Main = GetBBBMainAnimInstanceThreadSafe();
    const float DeltaYaw = FMath::Abs(FMath::FindDeltaAngleDegrees(
        Main->SourceActorRotation.Yaw,
        Main->SourceFacingWorld.Yaw));
    return DeltaYaw <= FMath::Max(MaxAngleDegrees, 0.0f);
}

FVector UBBBAnimInstance::CalculateVelocityAcceleration(FVector Current, FVector Previous, double DeltaTime)
{
    return (Current - Previous) / FMath::Max(DeltaTime, 0.001);
}

bool UBBBAnimInstance::MatchesLandingSpeed(FVector Landing, double Threshold, bool bHeavy)
{
    constexpr double MinLightLandDownwardSpeed = 140.0;
    const double DownwardSpeed = -Landing.Z;
    const double Limit = FMath::Abs(Threshold);
    if (bHeavy)
    {
        return DownwardSpeed >= Limit;
    }
    return DownwardSpeed >= MinLightLandDownwardSpeed && DownwardSpeed < Limit;
}

UAimOffsetBlendSpace *UBBBAnimInstance::GetCurrentAimOffset() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    return (Main && Main->SourceLocomotionAnimSet) ? Main->SourceLocomotionAnimSet->AimOffset.Get() : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectIdleSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    if (!Set)
    {
        return nullptr;
    }
    if (Main->bSourceCrouching && Set->CrouchIdle)
    {
        return Set->CrouchIdle.Get();
    }
    if (Main->IsStrafeFacing() && Set->AimIdle)
    {
        return Set->AimIdle.Get();
    }
    return Set->StandIdle.Get();
}

UAnimSequence *UBBBAnimInstance::SelectTurnInPlaceSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    if (Main && Main->LatchedTurnInPlaceSequence)
    {
        return Main->LatchedTurnInPlaceSequence.Get();
    }
    return SelectIdleSequence();
}

UAnimSequence *UBBBAnimInstance::SelectStartSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    if (Main && Main->LatchedStartSequence)
    {
        return Main->LatchedStartSequence.Get();
    }
    return SelectCycleSequence();
}

UAnimSequence *UBBBAnimInstance::SelectCycleSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    if (!Set)
    {
        return nullptr;
    }
    if (Main->bSourceCrouching)
    {
        const EBBBLocomotionDirection4 Dir = Main->IsOrientToMovement() ? EBBBLocomotionDirection4::Forward : Main->Direction4;
        if (UAnimSequence *Seq = Set->CrouchCycles.Select(Dir))
        {
            return Seq;
        }
        return Set->CrouchIdle ? Set->CrouchIdle.Get() : Set->StandIdle.Get();
    }
    if (Main->IsSprinting() && Set->SprintCycle)
    {
        return Set->SprintCycle.Get();
    }
    const EBBBLocomotionDirection8 Dir = Main->IsOrientToMovement() ? EBBBLocomotionDirection8::Forward : Main->Direction8;
    if (Main->IsRunning())
    {
        if (UAnimSequence *Seq = Set->JogCycles.Select(Dir))
        {
            return Seq;
        }
    }
    if (Main->IsStrafeFacing())
    {
        if (UAnimSequence *Seq = Set->AimWalkCycles.Select(Dir))
        {
            return Seq;
        }
    }
    if (UAnimSequence *Seq = Set->WalkCycles.Select(Dir))
    {
        return Seq;
    }
    return Set->StandIdle.Get();
}

UAnimSequence *UBBBAnimInstance::SelectPivotSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    if (Main && Main->LatchedPivotSequence)
    {
        return Main->LatchedPivotSequence.Get();
    }
    return SelectCycleSequence();
}

UAnimSequence *UBBBAnimInstance::SelectStopSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    if (Main && Main->LatchedStopSequence)
    {
        return Main->LatchedStopSequence.Get();
    }
    return SelectIdleSequence();
}

UAnimSequence *UBBBAnimInstance::SelectJumpStartSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->JumpStart ? Set->JumpStart.Get() : Set->FallLoop.Get()) : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectFallLoopSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->FallLoop ? Set->FallLoop.Get() : Set->StandIdle.Get()) : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectLandSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->JumpLand ? Set->JumpLand.Get() : Set->StandIdle.Get()) : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectSlideEntrySequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    if (Main && Main->LatchedSlideEntrySequence)
    {
        return Main->LatchedSlideEntrySequence.Get();
    }
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->SlideEntryLeft ? Set->SlideEntryLeft.Get() : Set->SlideLoop.Get()) : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectSlideLoopSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->SlideLoop ? Set->SlideLoop.Get() : Set->CrouchIdle.Get()) : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectSlideExitSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    if (Main && Main->LatchedSlideExitSequence)
    {
        return Main->LatchedSlideExitSequence.Get();
    }
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->SlideExitStandIdle ? Set->SlideExitStandIdle.Get() : Set->StandIdle.Get()) : nullptr;
}

void UBBBAnimInstance::NativeThreadSafeUpdateAnimation(const float DeltaSeconds)
{
    Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

    if (GetBBBMainAnimInstanceThreadSafe() != this)
    {
        return;
    }

    const FVector PlanarVelocity(SourceVelocity.X, SourceVelocity.Y, 0.0f);
    if (!bLeanInitialized || DeltaSeconds <= UE_KINDA_SMALL_NUMBER)
    {
        PreviousPlanarVelocity = PlanarVelocity;
        bLeanInitialized = true;
        return;
    }

    // 对齐 GASP Get_LeanAmount / CalculateRelativeAccelerationAmount：
    // 仅基于归一化后的角色局部侧向加速度驱动轻度压弯，不再叠加鼠标转向角速度 YawRate
    const FVector VelocityAcceleration = (PlanarVelocity - PreviousPlanarVelocity) / DeltaSeconds;
    PreviousPlanarVelocity = PlanarVelocity;

    const bool bAccelerating = FVector::DotProduct(SourceAcceleration, SourceVelocity) > 0.0;
    const float NormDivisor = bAccelerating
        ? FMath::Max(SourceMaxAcceleration, 1.0f)
        : FMath::Max(SourceBrakingDecelerationWalking, 1.0f);
    const FVector ClampedAccel = VelocityAcceleration.GetClampedToMaxSize(NormDivisor) / NormDivisor;
    const FRotator YawRotator(0.0f, SourceActorRotation.Yaw, 0.0f);
    const FVector LocalRelativeAccel = YawRotator.UnrotateVector(ClampedAccel);

    const float PlanarSpeed = PlanarVelocity.Size();
    const float SpeedScale = FMath::GetMappedRangeValueClamped(
        FVector2D(165.0f, 375.0f),
        FVector2D(0.5f, 1.0f),
        PlanarSpeed);
    const float MovingAlpha = FMath::GetMappedRangeValueClamped(
        FVector2D(80.0f, 220.0f),
        FVector2D(0.0f, 1.0f),
        PlanarSpeed);

    // 映射至 [-16, 16] 度并配合克制权重，避免与冲刺转向动画自带压弯双重叠加
    const float TargetLeanAngle = FMath::Clamp(LocalRelativeAccel.Y * SpeedScale * 16.0f, -16.0f, 16.0f);

    const bool bCanLean = bSourceMovingOnGround
        && !bSourceSliding
        && !bSourceCrouching
        && SourceLifePhase == EBBBCharacterLifePhase::Alive
        && SourcePhysicalPhase == EBBBCharacterPhysicalPhase::Animated;
    const float TargetAlpha = bCanLean
        ? (bSourceAiming ? 0.25f * MovingAlpha : 0.50f * MovingAlpha)
        : 0.0f;

    LeanAngle = FMath::FInterpTo(LeanAngle, TargetLeanAngle, DeltaSeconds, 5.0f);
    LeanAlpha = FMath::FInterpTo(LeanAlpha, TargetAlpha, DeltaSeconds, 8.0f);

    // 刷新纯状态机方向、滞回、扭曲角、播放倍率、瞄准偏移与一次性状态锁存序列
    Speed2D = PlanarSpeed;
    const bool bHasMoveInput = SourceMovementInput.SizeSquared2D() > 0.0025f;
    const bool bHasAccel = SourceAcceleration.SizeSquared2D() > 25.0f;
    bIsMoving = bHasMoveInput && (Speed2D > 5.0f || bHasAccel);

    const FVector InputVec = bHasAccel ? SourceAcceleration : SourceMovementInput;
    if (InputVec.SizeSquared2D() > 1.0e-4f)
    {
        InputAngle = ComputeRelativePlanarAngle(InputVec, SourceActorRotation.Yaw);
    }
    if (Speed2D > 10.0f)
    {
        LocomotionAngle = ComputeRelativePlanarAngle(PlanarVelocity, SourceActorRotation.Yaw);
        LastLocomotionAngle = LocomotionAngle;
        Direction8 = UBBBLocomotionAnimSet::SelectDirection8(LocomotionAngle, Direction8, 8.0f);
        Direction4 = UBBBLocomotionAnimSet::SelectDirection4(LocomotionAngle, Direction4, 10.0f);
    }
    else if (bIsMoving)
    {
        LocomotionAngle = InputAngle;
        LastLocomotionAngle = InputAngle;
        Direction8 = UBBBLocomotionAnimSet::SelectDirection8(InputAngle, Direction8, 8.0f);
        Direction4 = UBBBLocomotionAnimSet::SelectDirection4(InputAngle, Direction4, 10.0f);
    }

    float TargetWarpAngle = 0.0f;
    if (bSourceMovingOnGround && bIsMoving && !bSourceSliding)
    {
        if (IsOrientToMovement() || IsSprinting())
        {
            TargetWarpAngle = FMath::Clamp(LocomotionAngle, -45.0f, 45.0f);
        }
        else if (bSourceCrouching)
        {
            const float Authored = UBBBLocomotionAnimSet::GetAuthoredAngle4(Direction4);
            TargetWarpAngle = FMath::Clamp(FMath::FindDeltaAngleDegrees(Authored, LocomotionAngle), -45.0f, 45.0f);
        }
        else
        {
            const float Authored = UBBBLocomotionAnimSet::GetAuthoredAngle8(Direction8);
            TargetWarpAngle = FMath::Clamp(FMath::FindDeltaAngleDegrees(Authored, LocomotionAngle), -30.0f, 30.0f);
        }
    }
    OrientationWarpingAngle = FMath::FInterpTo(OrientationWarpingAngle, TargetWarpAngle, DeltaSeconds, 12.0f);

    const UBBBLocomotionAnimSet *Set = SourceLocomotionAnimSet.Get();
    float RefSpeed = 165.0f;
    if (Set)
    {
        if (bSourceCrouching)
        {
            RefSpeed = Set->CrouchRefSpeed;
        }
        else if (IsSprinting())
        {
            RefSpeed = Set->SprintRefSpeed;
        }
        else if (IsRunning())
        {
            RefSpeed = Set->JogRefSpeed;
        }
        else
        {
            RefSpeed = IsStrafeFacing() ? Set->AimWalkRefSpeed : Set->WalkRefSpeed;
        }
    }
    const float TargetPlayRate = bIsMoving ? FMath::Clamp(Speed2D / FMath::Max(RefSpeed, 50.0f), 0.75f, 1.35f) : 1.0f;
    CyclePlayRate = FMath::FInterpTo(CyclePlayRate, TargetPlayRate, DeltaSeconds, 10.0f);

    const float FacingDeltaYaw = FMath::FindDeltaAngleDegrees(SourceActorRotation.Yaw, SourceFacingWorld.Yaw);
    const float FacingPitch = FMath::Clamp(FMath::UnwindDegrees(SourceFacingWorld.Pitch), -90.0f, 90.0f);
    const bool bCanAimOffset = Set && Set->AimOffset
        && !bSourceSliding
        && SourceLifePhase == EBBBCharacterLifePhase::Alive
        && SourcePhysicalPhase == EBBBCharacterPhysicalPhase::Animated
        && (IsStrafeFacing() || bSourceAiming);
    AimOffsetAlpha = FMath::FInterpTo(AimOffsetAlpha, bCanAimOffset ? 1.0f : 0.0f, DeltaSeconds, 10.0f);
    AimOffsetYaw = FMath::FInterpTo(AimOffsetYaw, bCanAimOffset ? FMath::Clamp(FacingDeltaYaw, -90.0f, 90.0f) : 0.0f, DeltaSeconds, 14.0f);
    AimOffsetPitch = FMath::FInterpTo(AimOffsetPitch, bCanAimOffset ? FacingPitch : 0.0f, DeltaSeconds, 14.0f);

    bShouldTurnInPlace = bSourceMovingOnGround
        && !bIsMoving
        && !bSourceSliding
        && !bSourceCrouching
        && IsStrafeFacing()
        && FMath::Abs(FacingDeltaYaw) >= 55.0f;

    bShouldPivot = bSourceMovingOnGround
        && bIsMoving
        && Speed2D >= 110.0f
        && !bSourceCrouching
        && !IsSprinting()
        && FMath::Abs(FMath::FindDeltaAngleDegrees(LocomotionAngle, InputAngle)) >= 135.0f;

    // 状态进入瞬间锁存一次性过渡序列
    if (Set)
    {
        if (bShouldTurnInPlace && !bPreviousTurnInPlace)
        {
            const bool bRight = FacingDeltaYaw >= 0.0f;
            const bool bLarge = FMath::Abs(FacingDeltaYaw) >= 135.0f;
            const bool bAim = IsStrafeFacing() && Set->AimIdle != nullptr;
            if (bAim)
            {
                LatchedTurnInPlaceSequence = bLarge
                    ? (bRight ? Set->AimTurn180Right : Set->AimTurn180Left)
                    : (bRight ? Set->AimTurn90Right : Set->AimTurn90Left);
            }
            if (!bAim || !LatchedTurnInPlaceSequence)
            {
                LatchedTurnInPlaceSequence = bLarge
                    ? (bRight ? Set->Turn180Right : Set->Turn180Left)
                    : (bRight ? Set->Turn90Right : Set->Turn90Left);
            }
        }

        if (bIsMoving && !bPreviousMoving)
        {
            const EBBBLocomotionDirection4 StartDir = IsOrientToMovement()
                ? EBBBLocomotionDirection4::Forward
                : UBBBLocomotionAnimSet::SelectDirection4(InputAngle, Direction4, 0.0f);
            if (bSourceCrouching)
            {
                LatchedStartSequence = Set->CrouchStarts.Select(StartDir);
            }
            else if (IsSprinting() && Set->SprintStart)
            {
                LatchedStartSequence = Set->SprintStart;
            }
            else if (IsRunning())
            {
                LatchedStartSequence = Set->JogStarts.Select(StartDir);
            }
            else if (IsStrafeFacing() && Set->AimWalkStarts.Forward)
            {
                LatchedStartSequence = Set->AimWalkStarts.Select(StartDir);
            }
            else
            {
                LatchedStartSequence = Set->WalkStarts.Select(StartDir);
            }
        }

        if (!bIsMoving && bPreviousMoving)
        {
            const EBBBLocomotionDirection4 StopDir = IsOrientToMovement()
                ? EBBBLocomotionDirection4::Forward
                : UBBBLocomotionAnimSet::SelectDirection4(LastLocomotionAngle, Direction4, 0.0f);
            if (bSourceCrouching)
            {
                LatchedStopSequence = Set->CrouchStops.Select(StopDir);
            }
            else if (IsSprinting() && Set->SprintStop)
            {
                LatchedStopSequence = Set->SprintStop;
            }
            else if (IsRunning())
            {
                LatchedStopSequence = Set->JogStops.Select(StopDir);
            }
            else if (IsStrafeFacing() && Set->AimWalkStops.Forward)
            {
                LatchedStopSequence = Set->AimWalkStops.Select(StopDir);
            }
            else
            {
                LatchedStopSequence = Set->WalkStops.Select(StopDir);
            }
        }

        if (bShouldPivot && !bPreviousPivot)
        {
            const EBBBLocomotionDirection4 PivotDir = IsOrientToMovement()
                ? EBBBLocomotionDirection4::Forward
                : UBBBLocomotionAnimSet::SelectDirection4(InputAngle, Direction4, 0.0f);
            if (IsRunning())
            {
                LatchedPivotSequence = Set->JogPivots.Select(PivotDir);
            }
            else if (IsStrafeFacing() && Set->AimWalkPivots.Forward)
            {
                LatchedPivotSequence = Set->AimWalkPivots.Select(PivotDir);
            }
            else
            {
                LatchedPivotSequence = Set->WalkPivots.Select(PivotDir);
            }
        }

        if (bSourceSliding && !bPreviousSliding)
        {
            bSlideUseRightFoot = !bSlideUseRightFoot;
            LatchedSlideEntrySequence = bSlideUseRightFoot
                ? (Set->SlideEntryRight ? Set->SlideEntryRight : Set->SlideEntryLeft)
                : (Set->SlideEntryLeft ? Set->SlideEntryLeft : Set->SlideEntryRight);
        }

        if (!bSourceSliding && bPreviousSliding)
        {
            if (bSourceCrouching || bSourceCrouchRequested)
            {
                LatchedSlideExitSequence = bHasMoveInput ? Set->SlideExitCrouchWalk : Set->SlideExitCrouchIdle;
            }
            else if (!bHasMoveInput)
            {
                LatchedSlideExitSequence = Set->SlideExitStandIdle;
            }
            else if (bSourceRunRequested && !bSourceAiming)
            {
                LatchedSlideExitSequence = Set->SlideExitRun;
            }
            else
            {
                LatchedSlideExitSequence = Set->SlideExitWalk;
            }
        }
    }

    bPreviousMoving = bIsMoving;
    bPreviousSliding = bSourceSliding;
    bPreviousTurnInPlace = bShouldTurnInPlace;
    bPreviousPivot = bShouldPivot;
}

UBBBAnimInstance *UBBBAnimInstance::GetBBBMainAnimInstanceThreadSafe() const
{
    // 优先取得骨骼网格上的主动画实例保证链接层读取统一状态
    UBBBAnimInstance *MainAnimInstance = Cast<UBBBAnimInstance>(Blueprint_GetMainAnimInstance());
    if (MainAnimInstance)
    {
        return MainAnimInstance;
    }

    return const_cast<UBBBAnimInstance *>(this);
}

//------------------------------------------------------------------------------

void UBBBAnimInstance::PublishAnimationFacts(
    const FBBBCharacterAnimationFactState &FactState,
    const FBBBCharacterRecoilState &RecoilState, const FBBBCharacterWeaponHandlingState &HandlingState)
{
    bWeaponAnimationBound = FactState.bWeaponAnimationBound;
    PublishedFireSequence = FactState.WeaponFireSequence;
    PublishedSecondsSinceFire = FactState.WeaponSecondsSinceFire;
    SourceLifePhase = FactState.LifePhase;
    SourceLocomotionAnimSet = FactState.LocomotionAnimSet;
    // 角色的移动和动作都更新完再复制到动画实例
    // 动画图从这份数据取值 不需要在求姿势时再去角色身上逐项查
    SourceActorLocation = FactState.ActorLocation;
    SourceActorRotation = FactState.ActorRotation;
    SourceMeshWorldTransform = FactState.MeshWorldTransform;
    SourceVelocity = FactState.Velocity;
    SourceLastUpdateVelocity = FactState.LastUpdateVelocity;
    SourceFootBaseTranslationDelta = FactState.FootBaseTranslationDelta;
    SourceAcceleration = FactState.Acceleration;
    SourceMaxAcceleration = FactState.MaxAcceleration;
    SourceFacingWorld = FactState.FacingWorld;
    SourceControlRotation = FactState.ControlRotation;
    SourceMovementInput = FactState.MovementInput;
    SourceBlockingSurfaceNormal = FactState.BlockingSurfaceNormal;
    SourceSecondaryBlockingSurfaceNormal = FactState.SecondaryBlockingSurfaceNormal;
    SourceRecoilAngles = RecoilState.Angles;
    SourceWeaponPoseOffsetAngles = HandlingState.PoseOffsetAngles;
    SourceWeaponAimFollowSpeed = HandlingState.AimFollowSpeed;
    SourceMinTargetDistance = HandlingState.MinTargetDistance;
    SourceWeaponBackwardRecoilStrength = HandlingState.BackwardRecoilStrength;
    SourceWeaponRecoilAnimation = HandlingState.RecoilAnimation.Get();
    SourceMovementMode = FactState.MovementMode;
    bSourceRunning = FactState.bIsRunning;
    bSourceSprinting = FactState.bIsSprinting;
    bSourceSliding = FactState.bIsSliding;
    bSourceCrouchRequested = FactState.bCrouchRequested;
    bSourceRunRequested = FactState.bRunRequested;

    SourceGroundFriction = FactState.GroundFriction;
    SourceBrakingFriction = FactState.BrakingFriction;
    SourceBrakingFrictionFactor = FactState.BrakingFrictionFactor;
    SourceBrakingDecelerationWalking = FactState.BrakingDecelerationWalking;
    SourceMaxSpeed = FactState.MaxSpeed;
    SourceBrakingSubStepTime = FactState.BrakingSubStepTime;
    bSourceUseSeparateBrakingFriction = FactState.bUseSeparateBrakingFriction;
    SourceGravityZ = FactState.GravityZ;

    bSourceMovingOnGround = FactState.bIsMovingOnGround;
    bSourceCrouching = FactState.bIsCrouching;
    bSourceOrientToMovement = FactState.bOrientRotationToMovement;
    GroundDistance = FactState.GroundDistance;
    bSourceAiming = FactState.bIsAiming;
    SourceEquipmentType = FactState.EquipmentType;
    SourceCharacterGripPose = FactState.CharacterGripPose;
    SourceCharacterFireGripPose = FactState.CharacterFireGripPose;
    bSourceFire = FactState.bFire;
    SourceRightHandGripRotationOffset = FactState.RightHandGripRotationOffset;
    SourceItemType = FactState.ItemType;
    SourceAimTargetComponentSpace = FactState.AimTargetComponentSpace;
    SourceMuzzleTransformHandRSpace = FactState.MuzzleTransformHandRSpace;
    bSourceHasMuzzle = FactState.bHasMuzzle;
}

//------------------------------------------------------------------------------

TStaticArray<TObjectPtr<UAnimMontage> *, 5> UBBBAnimInstance::GetMontageContributions()
{
    return {
        &FullBodyMontageContribution,
        &UpperBodyMontageContribution,
        &FullBodyAdditivePreAimMontageContribution,
        &UpperBodyAdditiveMontageContribution,
        &AdditiveHitReactMontageContribution};
}

TStaticArray<const TObjectPtr<UAnimMontage> *, 5> UBBBAnimInstance::GetMontageContributions() const
{
    return {
        &FullBodyMontageContribution,
        &UpperBodyMontageContribution,
        &FullBodyAdditivePreAimMontageContribution,
        &UpperBodyAdditiveMontageContribution,
        &AdditiveHitReactMontageContribution};
}

TObjectPtr<UAnimMontage> *UBBBAnimInstance::FindMontageContribution(const FName SlotName)
{
    if (SlotName == BBBCharacterMontageSlots::FullBody)
    {
        return &FullBodyMontageContribution;
    }

    if (SlotName == BBBCharacterMontageSlots::UpperBody)
    {
        return &UpperBodyMontageContribution;
    }

    if (SlotName == BBBCharacterMontageSlots::FullBodyAdditivePreAim)
    {
        return &FullBodyAdditivePreAimMontageContribution;
    }

    if (SlotName == BBBCharacterMontageSlots::UpperBodyAdditive)
    {
        return &UpperBodyAdditiveMontageContribution;
    }

    if (SlotName == BBBCharacterMontageSlots::AdditiveHitReact)
    {
        return &AdditiveHitReactMontageContribution;
    }


    return nullptr;
}

const TObjectPtr<UAnimMontage> *UBBBAnimInstance::FindMontageContribution(const FName SlotName) const
{
    return const_cast<UBBBAnimInstance *>(this)->FindMontageContribution(SlotName);
}

bool UBBBAnimInstance::RegisterMontageContribution(
    const FName SlotName,
    UAnimMontage *Montage)
{
    TObjectPtr<UAnimMontage> *Contribution = FindMontageContribution(SlotName);
    if (!ensureMsgf(Contribution, TEXT("无法识别角色固定蒙太奇槽位 %s"), *SlotName.ToString()))
    {
        return false;
    }

    if (!Montage)
    {
        *Contribution = nullptr;
        return true;
    }

    // 固定槽位只保留本次贡献 替换时由表现层淡出旧动画
    *Contribution = Montage;
    if (Montage_Play(Montage, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, true) > 0.0f)
    {
        return true;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("角色蒙太奇注册失败 Slot=%s Montage=%s"),
        *SlotName.ToString(),
        *GetNameSafe(Montage));
    *Contribution = nullptr;
    return false;
}

void UBBBAnimInstance::ClearMontageContributions()
{
    for (TObjectPtr<UAnimMontage> *Contribution : GetMontageContributions())
    {
        *Contribution = nullptr;
    }
}

void UBBBAnimInstance::UpdateMontageContributions()
{
    for (TObjectPtr<UAnimMontage> *Contribution : GetMontageContributions())
    {
        if (!Contribution->Get())
        {
            continue;
        }

        // 暂停的攀爬尾姿仍属于状态过渡 不能按停止推进清除
        if (Montage_IsActive(Contribution->Get()))
        {
            continue;
        }

        *Contribution = nullptr;
    }
}

//------------------------------------------------------------------------------

UBBBEquipmentAnimInstance *UBBBAnimInstance::TryGetWeaponAnimInstance() const
{
    // 武器动画实例允许为空未装备时由调用方获得默认回退
    return GetBBBMainAnimInstanceThreadSafe()->WeaponAnimInstance.Get();
}

UAnimSequence *UBBBAnimInstance::GetCharacterGripPose() const
{
    return GetBBBMainAnimInstanceThreadSafe()->SourceCharacterGripPose.Get();
}

FTransform UBBBAnimInstance::TryGetMuzzleTransformHandRSpace() const
{
    return GetBBBMainAnimInstanceThreadSafe()->SourceMuzzleTransformHandRSpace;
}

FVector UBBBAnimInstance::GetLeftHandIKPosition() const
{
    const UBBBEquipmentAnimInstance *Weapon = TryGetWeaponAnimInstance();
    if (Weapon)
    {
        return Weapon->GetLeftHandTargetHandRSpace();
    }

    return FVector::ZeroVector;
}

FRotator UBBBAnimInstance::GetLeftHandIKRotation() const
{
    const UBBBEquipmentAnimInstance *Weapon = TryGetWeaponAnimInstance();
    if (Weapon)
    {
        return Weapon->GetLeftHandTargetHandRSpaceRotation();
    }

    return FRotator::ZeroRotator;
}

bool UBBBAnimInstance::HasLeftHandIKTarget() const
{
    const UBBBEquipmentAnimInstance *Weapon = TryGetWeaponAnimInstance();
    if (Weapon)
    {
        return Weapon->HasLeftHandTarget();
    }

    return false;
}

void UBBBAnimInstance::BindWeaponAnimInstance(UBBBEquipmentAnimInstance *InWeaponAnimInstance)
{
    GetBBBMainAnimInstanceThreadSafe()->WeaponAnimInstance = InWeaponAnimInstance;
}
