#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/Processors/BBBCharacterLocomotionProcessor.h"

#include "BBBWork/UBBBNexus/Character/Config/Locomotion/BBBLocomotionConfig.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/Context/BBBCharacterLocomotionUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/States/BBBCharacterControlState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/States/BBBCharacterLocomotionState.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/ExternalDomain/States/BBBCharacterNetworkIdentityState.h"
#include "Curves/CurveFloat.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterLifeState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentDefinition.h"

namespace
{
float ResolveMovementScale(const float Scale)
{
    return FMath::IsFinite(Scale) && Scale > 0.0f ? Scale : 1.0f;
}

// 将二维移动意图转换为控制器朝向下的世界方向
FVector ResolveWorldMoveDirection(
    const ACharacter &Character,
    const FBBBCharacterControlState &ControlData)
{
    return ControlData.MoveWorld.GetSafeNormal2D();
}

// 检查跑步意图和移动方向是否满足跑步条件
bool CanRun(
    const ACharacter &Character,
    const FBBBCharacterControlState &ControlData,
    const FBBBCharacterLocomotionConfig &Config,
    const bool bStrafeFacing)
{
    if (!ControlData.bRun)
    {
        return false;
    }

    const FVector WorldMoveDirection = ResolveWorldMoveDirection(Character, ControlData);
    if (WorldMoveDirection.IsNearlyZero())
    {
        return false;
    }

    // 自由朝向模式下角色面向移动方向 任意方向均允许奔跑与冲刺
    if (!bStrafeFacing)
    {
        return true;
    }

    const float DirectionYaw = WorldMoveDirection.Rotation().Yaw;
    // 扫射/开火模式下只允许朝向视角前向扇区奔跑
    const float DirectionDelta = FMath::Abs(FMath::FindDeltaAngleDegrees(
        ControlData.FacingWorld.Yaw,
        DirectionYaw));
    return DirectionDelta < Config.RunDirectionLimit;
}

// 松开移动后保留制动阶段的跑步状态 避免动画提前退回步行
bool ResolveRun(
    const ACharacter &Character,
    const FBBBCharacterControlState &ControlData,
    const FBBBCharacterLocomotionConfig &Config,
    const bool bWasRunning,
    const FVector &CurrentVelocity,
    const bool bStrafeFacing)
{
    const bool bFullMovementInput = ControlData.MoveWorld.Size() >= Config.AnalogRunThreshold;

    if (ControlData.bAim || ControlData.bCrouch)
    {
        return false;
    }

    if (ControlData.MoveWorld.IsNearlyZero()
        && CurrentVelocity.SizeSquared2D() > FMath::Square(1.0f)
        && bWasRunning)
    {
        return true;
    }

    return bFullMovementInput && CanRun(Character, ControlData, Config, bStrafeFacing);
}

// 体力不足时冲刺回落普通奔跑
bool ResolveSprint(
    const bool bRun,
    const FBBBCharacterControlState &ControlData,
    const bool bWasSprinting,
    const FVector &CurrentVelocity,
    const bool bCanSprint)
{
    if (!bCanSprint)
    {
        return false;
    }

    if (!bRun)
    {
        return false;
    }

    if (ControlData.MoveWorld.IsNearlyZero())
    {
        return bWasSprinting && CurrentVelocity.SizeSquared2D() > FMath::Square(1.0f);
    }

    return true;
}

// 根据局部速度和方向曲线得到方向映射值
float ResolveDirectionMap(
    const ACharacter &Character,
    const UCharacterMovementComponent &Movement,
    const UCurveFloat &DirectionCurve)
{
    const FVector LocalVelocity = Character.GetActorTransform().InverseTransformVectorNoScale(
        Movement.Velocity);
    const float DirectionAngle = FMath::Abs(FMath::RadiansToDegrees(
        FMath::Atan2(LocalVelocity.Y, LocalVelocity.X)));
    return FMath::Clamp(DirectionCurve.GetFloatValue(DirectionAngle), 0.0f, 2.0f);
}

// 在不同方向速度之间进行插值
float ResolveDirectionalSpeed(const FVector &Speeds, const float DirectionMap)
{
    if (DirectionMap < 1.0f)
    {
        return FMath::Lerp(Speeds.X, Speeds.Y, DirectionMap);
    }

    return FMath::Lerp(Speeds.Y, Speeds.Z, DirectionMap - 1.0f);
}

// 根据当前冲刺与跑步状态选择方向速度
float ResolveMaxSpeed(
    const FBBBCharacterLocomotionConfig &Config,
    const bool bRun,
    const bool bSprint,
    const float DirectionMap)
{
    if (bSprint)
    {
        return ResolveDirectionalSpeed(Config.SprintSpeeds, DirectionMap);
    }

    if (bRun)
    {
        return ResolveDirectionalSpeed(Config.RunSpeeds, DirectionMap);
    }

    return ResolveDirectionalSpeed(Config.WalkSpeeds, DirectionMap);
}

// 坡度相对滑行方向的有符号角度 下坡为正
float ResolveSlideSlopeDegrees(const UCharacterMovementComponent &Movement)
{
    if (!Movement.CurrentFloor.bBlockingHit)
    {
        return 0.0f;
    }

    const FVector Normal = Movement.CurrentFloor.HitResult.ImpactNormal.GetSafeNormal();
    if (Normal.IsNearlyZero())
    {
        return 0.0f;
    }

    const float UpDot = FMath::Clamp(FVector::DotProduct(Normal, FVector::UpVector), -1.0f, 1.0f);
    const float SlopeDegrees = FMath::RadiansToDegrees(FMath::Acos(UpDot));
    const FVector DownHill = FVector::VectorPlaneProject(FVector::DownVector, Normal).GetSafeNormal();
    if (DownHill.IsNearlyZero())
    {
        return 0.0f;
    }

    return SlopeDegrees * FVector::DotProduct(Movement.Velocity.GetSafeNormal2D(), DownHill);
}

float ResolveSlideMaxSpeed(
    const FBBBCharacterLocomotionConfig &Config,
    const float SignedSlopeDegrees)
{
    if (SignedSlopeDegrees <= Config.SlideShallowSlopeAngle)
    {
        return Config.SlideFlatGroundSpeed;
    }

    const float DownAlpha = FMath::Clamp(
        FMath::GetRangePct(Config.SlideShallowSlopeAngle, Config.SlideSteepSlopeAngle, SignedSlopeDegrees),
        0.0f,
        1.0f);
    return FMath::Lerp(Config.SlideShallowSlopeSpeed, Config.SlideSteepSlopeSpeed, DownAlpha);
}

float ResolveSlideDeceleration(
    const FBBBCharacterLocomotionConfig &Config,
    const float SignedSlopeDegrees)
{
    const float Uphill = -SignedSlopeDegrees;
    if (Uphill <= Config.SlideShallowSlopeAngle)
    {
        return Config.SlideFlatGroundDeceleration;
    }

    const float UpAlpha = FMath::Clamp(
        FMath::GetRangePct(Config.SlideShallowSlopeAngle, Config.SlideSteepSlopeAngle, Uphill),
        0.0f,
        1.0f);
    return FMath::Lerp(Config.SlideFlatGroundDeceleration, Config.SlideSteepSlopeDeceleration, UpAlpha);
}

void UpdateSlideState(
    FBBBCharacterLocomotionState &RuntimeData,
    const UCharacterMovementComponent &Movement,
    const bool bCrouchPressed,
    const FBBBCharacterLocomotionConfig &Config,
    const float DeltaSeconds,
    const bool bCanSpendStamina)
{
    const float Speed = Movement.Velocity.Size2D();
    const bool bOnGround = Movement.IsMovingOnGround();
    if (RuntimeData.bSlide)
    {
        const bool bBelowExitSpeed = Speed < Config.SlideExitSpeed;
        if (!bOnGround || (bBelowExitSpeed && RuntimeData.bSlideBelowExitSpeed))
        {
            RuntimeData.bSlide = false;
            RuntimeData.SlideElapsed = 0.0f;
            RuntimeData.bSlideBelowExitSpeed = false;
        }
        else
        {
            RuntimeData.SlideElapsed += FMath::Max(DeltaSeconds, 0.0f);
            RuntimeData.bSlideBelowExitSpeed = bBelowExitSpeed;
        }
        return;
    }

    // 这里检查的是刚按下蹲键的那一刻 按住不放不应该连续触发滑铲
    if (bOnGround && bCrouchPressed && Speed >= Config.SlideEnterSpeed && bCanSpendStamina)
    {
        RuntimeData.bSlide = true;
        RuntimeData.bSlideBelowExitSpeed = false;
        RuntimeData.SlideElapsed = 0.0f;
    }
}

void ApplySlideMovement(
    ACharacter &Character,
    UCharacterMovementComponent &Movement,
    FBBBCharacterLocomotionState &RuntimeData,
    const FBBBCharacterControlState &ControlData,
    const FBBBCharacterLocomotionConfig &Config,
    const float SpeedScale,
    const bool bMirror,
    const float DeltaSeconds)
{
    const float SignedSlope = ResolveSlideSlopeDegrees(Movement);
    float MaxSpeed = ResolveSlideMaxSpeed(Config, SignedSlope);
    const bool bBoost = !bMirror && RuntimeData.SlideElapsed < Config.SlideInitialBoostTime;
    if (bBoost)
    {
        MaxSpeed = FMath::Max(MaxSpeed, Config.SlideInitialBoostSpeed);
    }

    MaxSpeed = FMath::Max(MaxSpeed * FMath::Max(SpeedScale, 0.0f), 1.0f);
    Movement.MaxWalkSpeed = MaxSpeed;
    Movement.MaxWalkSpeedCrouched = MaxSpeed;
    Movement.GroundFriction = FMath::Max(Config.SlideGroundFriction, 0.0f);
    Movement.BrakingFriction = 0.0f;
    Movement.BrakingFrictionFactor = 0.0f;
    Movement.bUseSeparateBrakingFriction = false;
    Movement.BrakingDecelerationWalking = FMath::Max(ResolveSlideDeceleration(Config, SignedSlope), 0.0f);
    Movement.MaxAcceleration = 0.0f;
    if (bBoost)
    {
        Movement.MaxAcceleration = FMath::Max(Config.SlideInitialBoostAcceleration, 0.0f);
    }

    if (bMirror)
    {
        return;
    }

    const bool bHasInput = !ControlData.MoveWorld.IsNearlyZero();
    // 平地和上坡在初始加速后进入制动 下坡仍允许输入沿滑行方向加速
    const bool bDriveDownhill = bHasInput && SignedSlope > Config.SlideShallowSlopeAngle;
    if (!bBoost && bDriveDownhill)
    {
        Movement.MaxAcceleration = FMath::Max(Config.SlideAfterBoostAcceleration, 0.0f);
    }

    FVector Drive = Movement.Velocity.GetSafeNormal2D();
    const FVector Wish = ControlData.MoveWorld.GetSafeNormal2D();
    if (!Drive.IsNearlyZero() && !Wish.IsNearlyZero())
    {
        const float DeltaYaw = FMath::FindDeltaAngleDegrees(Drive.Rotation().Yaw, Wish.Rotation().Yaw);
        const float Yaw = Drive.Rotation().Yaw
            + DeltaYaw * FMath::Max(Config.SlideTurningStrength, 0.0f) * FMath::Max(DeltaSeconds, 0.0f);
        const FVector Turned = FRotator(0.0f, Yaw, 0.0f).Vector();
        const float PlanarSpeed = Movement.Velocity.Size2D();
        Movement.Velocity = FVector(Turned.X * PlanarSpeed, Turned.Y * PlanarSpeed, Movement.Velocity.Z);
        Drive = Turned;
    }

    if (!Drive.IsNearlyZero() && (bBoost || bDriveDownhill))
    {
        const float Scale = bBoost ? 1.0f : ControlData.MoveWorld.Size();
        Character.AddMovementInput(Drive, Scale);
    }

    if (!Movement.Velocity.GetSafeNormal2D().IsNearlyZero())
    {
        Character.SetActorRotation(FRotator(0.0f, Movement.Velocity.Rotation().Yaw, 0.0f));
    }
}

}

void FBBBCharacterLocomotionProcessor::Update(
    FBBBCharacterLocomotionUpdateContext &Context) const
{
    ACharacter &Character = Context.Character;
    UCharacterMovementComponent &Movement = Context.Movement;
    FBBBCharacterLocomotionState &RuntimeData = Context.LocomotionState;
    const FBBBCharacterControlState &ControlData = Context.ControlState;
    const bool bIsLocal = !Context.Execution.bIsMirror;
    const bool bCrouchPressed = bIsLocal && ControlData.bCrouch && !RuntimeData.bWasCrouchRequested;
    if (bIsLocal)
    {
        RuntimeData.bWasCrouchRequested = ControlData.bCrouch;
    }

    if (Context.Data.PhysicalPresentation.ReadPhysicalPresentationState().bRagdoll)
    {
        Character.StopJumping();
        Character.ConsumeMovementInputVector();
        Movement.StopMovementImmediately();
        Movement.ClearAccumulatedForces();
        Movement.CurrentRootMotion.Clear();
        Movement.RootMotionParams.Clear();
        Movement.DisableMovement();
        Movement.bOrientRotationToMovement = false;
        Movement.bUseControllerDesiredRotation = false;
        Movement.NetworkSmoothingMode = ENetworkSmoothingMode::Disabled;
        Character.GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        RuntimeData.bRun = false;
        RuntimeData.bSprint = false;
        RuntimeData.bSlide = false;
        RuntimeData.SlideElapsed = 0.0f;
        return;
    }
    if (Context.Data.PhysicalPresentation.ReadPhysicalPresentationState().RagdollSnapshot.Phase
            == EBBBCharacterPhysicalPhase::Recovering || !Context.Life.bActionsAllowed)
    {
        if (RuntimeData.bSlide)
        {
            RuntimeData.bSlide = false;
            RuntimeData.SlideElapsed = 0.0f;
            Movement.GroundFriction = FMath::Max(Context.Config.GroundFriction, 0.0f);
            Movement.BrakingDecelerationWalking = FMath::Max(Context.Config.BrakingDeceleration, 0.0f);
            Movement.BrakingFriction = FMath::Max(Context.Config.BrakingFriction, 0.0f);
        }
        return;
    }
    const FBBBCharacterLocomotionConfig &Config = Context.Config;
    const UCurveFloat &StrafeSpeedMapCurve = Context.StrafeSpeedMapCurve;
    // 仅在瞄准或开火时切入视角扫射朝向 其余常规移动采用自由朝向(OrientToMovement)
    // 对齐 GASP UpdateRotation_PreCMC：地面 RotationRate.Yaw = -1 由 OffsetRootBone 平滑表现，空中限制转向角速度
    const bool bStrafeFacing = ControlData.bAim || ControlData.bFire;
    Movement.bOrientRotationToMovement = !bStrafeFacing;
    Movement.bUseControllerDesiredRotation = Context.Execution.bIsMirror && bStrafeFacing;
    Movement.RotationRate.Yaw = Movement.IsMovingOnGround()
        ? -1.0f
        : FMath::Max(Config.AirRotationRateYaw, 0.0f);

    const auto &Stamina = Context.Data.Stamina.ReadStaminaState();
    const bool bCanSpendStamina =
        Stamina.bInitialized && !Stamina.bLockedUntilFull && Stamina.Current > 0.0f;
    // 已在冲刺允许持续用到耗尽；未在冲刺时重新起冲统一要求体力达到配置的最低起冲比例
    const float MinSprintStamina = Stamina.Maximum * FMath::Clamp(Stamina.SprintMinimumFraction, 0.0f, 1.0f);
    const bool bCanSprint = Stamina.bInitialized && Stamina.Current > 0.0f
        && (RuntimeData.bSprint || Stamina.Current >= MinSprintStamina);
    if (bIsLocal)
    {
        // 使用蹲伏与普通步态限速生效之前的水平速度裁决滑铲
        UpdateSlideState(
            RuntimeData, Movement, bCrouchPressed, Config, Context.DeltaSeconds, bCanSpendStamina);
        // 滑铲期间本机暂停生成站立跑步与冲刺状态
        if (RuntimeData.bSlide)
        {
            RuntimeData.bRun = false;
            RuntimeData.bSprint = false;
        }
    }

    const bool bWantsCrouch = ControlData.bCrouch || RuntimeData.bSlide;
    if (bIsLocal && bWantsCrouch)
    {
        Character.Crouch();
    }
    if (bIsLocal && !bWantsCrouch)
    {
        Character.UnCrouch();
    }

    if (RuntimeData.bSlide)
    {
        Movement.bOrientRotationToMovement = false;
        Movement.bUseControllerDesiredRotation = false;
        ApplySlideMovement(
            Character,
            Movement,
            RuntimeData,
            ControlData,
            Config,
            Context.Life.MovementSpeedScale,
            Context.Execution.bIsMirror,
            Context.DeltaSeconds);
        return;
    }

    // 瞄准或开火时本机即时对齐控制视角朝向 自由朝向模式由 CMC 按移动加速度自动旋转并保持静止朝向
    if (bIsLocal)
    {
        if (bStrafeFacing)
        {
            float Yaw = ControlData.FacingWorld.Yaw;
            if (!Movement.IsMovingOnGround())
            {
                const float YawStep = FMath::Max(Movement.RotationRate.Yaw, 0.0f)
                    * FMath::Max(Context.DeltaSeconds, 0.0f);
                Yaw = FMath::FixedTurn(Character.GetActorRotation().Yaw, Yaw, YawStep);
            }
            Character.SetActorRotation(FRotator(0.0f, Yaw, 0.0f));
        }
        // 跑步与冲刺只表示站立移动档位 蹲伏由 CMC 独立维护和复制
        RuntimeData.bRun = ResolveRun(
            Character,
            ControlData,
            Config,
            RuntimeData.bRun,
            Movement.Velocity,
            bStrafeFacing);
        RuntimeData.bSprint = ResolveSprint(
            RuntimeData.bRun,
            ControlData,
            RuntimeData.bSprint,
            Movement.Velocity,
            bCanSprint);
    }

    // 仅在瞄准或开火扫射朝向下按方向差限速 自由朝向始终保持前向全速 避免冲刺急转掉速打断冲刺态
    const float DirectionMap = bStrafeFacing
        ? ResolveDirectionMap(Character, Movement, StrafeSpeedMapCurve)
        : 0.0f;

    const auto *Equipment = Cast<ABBBEquipment>(Context.MainHandItem);
    const auto *Definition = IsValid(Equipment) ? Equipment->GetDefinition() : nullptr;
    const FBBBEquipmentMovementScale EquipmentScale = IsValid(Definition)
        ? Definition->MovementScale
        : FBBBEquipmentMovementScale{};
    const float SpeedScale = Context.Life.MovementSpeedScale
        * ResolveMovementScale(EquipmentScale.MaxSpeedScale);

    Movement.MaxWalkSpeed = FMath::Max(
        ResolveMaxSpeed(Config, RuntimeData.bRun, RuntimeData.bSprint, DirectionMap),
        1.0f) * SpeedScale;
    Movement.MaxWalkSpeedCrouched = FMath::Max(
        ResolveDirectionalSpeed(Config.CrouchSpeeds, DirectionMap),
        1.0f) * SpeedScale;

    // 对齐 GASP SandboxCharacter_CMC：冲刺随速度平滑降低加速度与地面摩擦，制动区分有输入/松手与刹停摩擦
    const float Speed2D = Movement.Velocity.Size2D();
    const float BaseMaxAcceleration = RuntimeData.bSprint
        ? FMath::GetMappedRangeValueClamped(
            FVector2D(300.0f, 700.0f),
            FVector2D(FMath::Max(Config.MaxAcceleration, 0.0f), FMath::Max(Config.SprintMinAcceleration, 0.0f)),
            Speed2D)
        : FMath::Max(Config.MaxAcceleration, 0.0f);
    const float GroundFriction = RuntimeData.bSprint
        ? FMath::GetMappedRangeValueClamped(
            FVector2D(0.0f, 500.0f),
            FVector2D(FMath::Max(Config.GroundFriction, 0.0f), FMath::Max(Config.SprintMinGroundFriction, 0.0f)),
            Speed2D)
        : FMath::Max(Config.GroundFriction, 0.0f);
    const bool bHasMoveInput = !ControlData.MoveWorld.IsNearlyZero();
    const float BrakingDeceleration = bHasMoveInput
        ? FMath::Max(Config.BrakingDecelerationWithInput, 0.0f)
        : FMath::Max(Config.BrakingDeceleration, 0.0f);
    const float BrakingFriction = Movement.GetCurrentAcceleration().IsNearlyZero()
        ? FMath::Max(Config.BrakingFriction, 0.0f)
        : 0.0f;

    Movement.MaxAcceleration = BaseMaxAcceleration
        * ResolveMovementScale(EquipmentScale.MaxAccelerationScale);
    Movement.BrakingDecelerationWalking = BrakingDeceleration;
    Movement.GroundFriction = GroundFriction;
    Movement.BrakingFriction = BrakingFriction;
    Movement.BrakingFrictionFactor = FMath::Max(Config.BrakingFrictionFactor, 0.0f);
    Movement.bUseSeparateBrakingFriction = true;

    // 镜像使用已恢复的移动档位更新共同配置 不重新执行输入或产生移动事实
    if (Context.Execution.bIsMirror)
    {
        return;
    }

    // 输入解析已登记跳跃意图. 移动阶段还要排除同帧蹲伏请求.
    if (!bWantsCrouch && ControlData.bJump)
    {
        Character.Jump();
    }


    if (ControlData.MoveWorld.IsNearlyZero())
    {
        return;
    }
    // 摇杆只推一半时还要保留一半的输入量 所以方向和长度分开传
    const FVector MoveWorld = ControlData.MoveWorld;
    Character.AddMovementInput(MoveWorld.GetSafeNormal(), MoveWorld.Size());
}
