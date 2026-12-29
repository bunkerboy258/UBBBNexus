#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/Processors/BBBCharacterLocomotionProcessor.h"

#include "BBBWork/UBBBNexus/Character/Config/Locomotion/BBBLocomotionConfig.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/Context/BBBCharacterLocomotionUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/States/BBBCharacterControlState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/States/BBBCharacterLocomotionState.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/ExternalDomain/States/BBBCharacterNetworkIdentityState.h"
#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Config/BBBCharacterConfig.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterLifeState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentDefinition.h"

namespace
{
float ResolveAccelerationScale(const float Scale)
{
    return FMath::IsFinite(Scale) && Scale > 0.0f ? Scale : 1.0f;
}

// 松开移动后保留制动阶段的跑步状态 避免动画提前退回步行
bool ResolveRun(
    const FBBBCharacterControlState &ControlData,
    const FBBBCharacterLocomotionConfig &Config,
    const bool bWasRunning,
    const FVector &CurrentVelocity)
{
    const bool bFullMovementInput = ControlData.MoveWorld.Size() >= Config.AnalogRunThreshold;

    if (ControlData.bAim || ControlData.bFire || ControlData.bCrouch)
    {
        return false;
    }

    if (ControlData.MoveWorld.IsNearlyZero()
        && CurrentVelocity.SizeSquared2D() > FMath::Square(1.0f)
        && bWasRunning)
    {
        return true;
    }

    return ControlData.bRun && bFullMovementInput;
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
    const FVector MoveIntent = bIsLocal ? ControlData.MoveWorld : RuntimeData.RestoredMovementInput;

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
        return;
    }
    if (Context.Data.PhysicalPresentation.ReadPhysicalPresentationState().RagdollSnapshot.Phase
            == EBBBCharacterPhysicalPhase::Recovering || !Context.Life.bActionsAllowed)
    {
        return;
    }
    const FBBBCharacterLocomotionConfig &Config = Context.Config;
    const auto *Equipment = Cast<ABBBEquipment>(Context.MainHandItem);
    const auto *Definition = IsValid(Equipment) ? Equipment->GetDefinition() : nullptr;
    // 徒手随移动方向转身 手持装备跟随视角
    Movement.bOrientRotationToMovement = false;
    Movement.bUseControllerDesiredRotation = false;
    Movement.RotationRate.Yaw = Movement.IsMovingOnGround()
        ? 900.0f
        : FMath::Max(Config.AirRotationRateYaw, 0.0f);

    const bool bWantsCrouch = ControlData.bCrouch;
    if (bIsLocal && bWantsCrouch)
    {
        Character.Crouch();
    }
    if (bIsLocal && !bWantsCrouch)
    {
        Character.UnCrouch();
    }

    if (bIsLocal)
    {
        const float CurrentYaw = Character.GetActorRotation().Yaw;
        // 空手静止时保留上一次朝向
        const bool bFreeFacing = !IsValid(Context.MainHandItem);
        const float MoveYaw = MoveIntent.IsNearlyZero(0.05f) ? CurrentYaw : MoveIntent.Rotation().Yaw;
        const float TargetYaw = bFreeFacing ? MoveYaw : ControlData.FacingWorld.Yaw;
        const float YawInterpSpeed = Movement.IsMovingOnGround() ? 18.0f : 6.0f;
        const float Alpha = 1.0f - FMath::Exp(-YawInterpSpeed * FMath::Max(Context.DeltaSeconds, 0.0f));
        const float SmoothYaw = FRotator::NormalizeAxis(
            CurrentYaw + FMath::FindDeltaAngleDegrees(CurrentYaw, TargetYaw) * Alpha);
        Character.SetActorRotation(FRotator(0.0f, SmoothYaw, 0.0f));
    }

    if (bIsLocal)
    {
        // 跑步只表示站立移动档位 蹲伏由 CMC 独立维护和复制
        RuntimeData.bRun = ResolveRun(
            ControlData,
            Config,
            RuntimeData.bRun,
            Movement.Velocity);
    }

    // 按当前装备的静态循环配置选速 首帧不等待动画蓝图求值
    UClass *Layer = IsValid(Equipment) ? Equipment->GetCharacterAnimationLayerClass().Get() : nullptr;
    if (!Layer)
    {
        Layer = CastChecked<ABBBCharacter>(&Character)->GetCharacterConfig().Animation.DefaultAnimationLayerClass.Get();
    }
    const auto *Defaults = Layer ? Layer->GetDefaultObject<UBBBAnimInstance>() : nullptr;
    if (const auto *Set = Defaults ? Defaults->LocomotionAnimSet.Get() : nullptr)
    {
        const auto &Ground = Context.AnimationFacts.Ground;
        const bool bMoving = Movement.Velocity.SizeSquared2D() > FMath::Square(8.0f);
        const FVector Direction = bMoving ? Movement.Velocity : MoveIntent;
        const float Angle = (bMoving || IsValid(Context.MainHandItem)) && !Direction.IsNearlyZero()
            ? FMath::FindDeltaAngleDegrees(Character.GetActorRotation().Yaw, Direction.Rotation().Yaw) : 0.0f;
        const auto Heading = UBBBLocomotionAnimSet::SelectDirection8(Angle, Ground.Direction, Ground.bReset ? 0.0f : 5.0f);
        const bool bAim = Context.Data.Aim.ReadAimState().bIsAiming
            || (Context.AnimationFacts.bHasMuzzle && (ControlData.bFire || Ground.FireHold > 0.0f));
        const float Scale = FMath::Max(Context.Life.MovementSpeedScale, 0.0f);
        Movement.MaxWalkSpeed = Set->GetCycleSpeed(Set->SelectCycle(Heading, false, RuntimeData.bRun, bAim)) * Scale;
        Movement.MaxWalkSpeedCrouched = Set->GetCycleSpeed(Set->SelectCycle(Heading, true, false, bAim)) * Scale;
        const float Limit = bWantsCrouch || Character.bIsCrouched ? Movement.MaxWalkSpeedCrouched : Movement.MaxWalkSpeed;
        Movement.MinAnalogWalkSpeed = FMath::Clamp(Config.MinAnalogWalkSpeed, 0.0f, Limit);
    }
    const FBBBEquipmentMovementScale EquipmentScale = IsValid(Definition)
        ? Definition->MovementScale
        : FBBBEquipmentMovementScale{};
    const bool bHasMoveInput = !MoveIntent.IsNearlyZero(0.05f);
    const float BrakingDeceleration = bHasMoveInput
        ? FMath::Max(Config.BrakingDecelerationWithInput, 0.0f)
        : FMath::Max(Config.BrakingDeceleration, 0.0f);
    const float BrakingFriction = !bHasMoveInput
        ? FMath::Max(Config.BrakingFriction, 0.0f)
        : 0.0f;

    Movement.MaxAcceleration = FMath::Max(Config.MaxAcceleration, 0.0f)
        * ResolveAccelerationScale(EquipmentScale.MaxAccelerationScale);
    Movement.BrakingDecelerationWalking = BrakingDeceleration;
    Movement.GroundFriction = FMath::Max(Config.GroundFriction, 0.0f);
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
