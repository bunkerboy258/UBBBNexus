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

/** 只读配置 不使用上一帧动画实例的播放结果 */
const UBBBLocomotionAnimSet *MotionConfig(const ACharacter &Character, const UBBBEquipmentDefinition *Definition)
{
    if (Definition && Definition->CharacterMotionSet)
    {
        return Definition->CharacterMotionSet;
    }

    const UClass *Layer = Definition && Definition->CharacterAnimationLayerClass
        ? Definition->CharacterAnimationLayerClass.Get()
        : CastChecked<ABBBCharacter>(&Character)->GetCharacterConfig().Animation.DefaultAnimationLayerClass.Get();
    const auto *Defaults = Layer ? Layer->GetDefaultObject<UBBBAnimInstance>() : nullptr;
    return Defaults ? Defaults->LocomotionAnimSet.Get() : nullptr;
}

/** 插值相邻两条轨迹的标定速度 保留两侧的不对称与后撤步 */
float TravelSpeed(const FBBBStrideSet &Strides, float Angle, bool bBackpedal)
{
    const float Sector = FRotator::NormalizeAxis(Angle) / 45.0f;
    const float Lower = FMath::FloorToFloat(Sector);
    const auto Speed = [&Strides, bBackpedal](float Index)
    {
        const auto Dir = UBBBLocomotionAnimSet::SelectDirection8(Index * 45.0f, EBBBLocomotionDirection8::Forward, 0.0f);
        const auto *Step = Strides.Find(Dir);
        if (!ensure(Step && Step->Speed > 0.0f))
        {
            return 0.0f;
        }

        return bBackpedal && Step->Backpedal ? Step->BackpedalSpeed : Step->Speed;
    };

    return FMath::Lerp(Speed(Lower), Speed(Lower + 1.0f), Sector - Lower);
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

    RuntimeData.bJumpRequested = false;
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
        RuntimeData.bHandling = false;
        RuntimeData.ShoulderSeconds = 0.0f;
        RuntimeData.bShouldered = false;
        return;
    }
    if (Context.Data.PhysicalPresentation.ReadPhysicalPresentationState().RagdollSnapshot.Phase
            == EBBBCharacterPhysicalPhase::Recovering || !Context.Life.bActionsAllowed)
    {
        RuntimeData.bShouldered = false;
        RuntimeData.ShoulderSeconds = 0.0f;
        RuntimeData.bHandling = false;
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

    const auto &Holding = Context.Data.Interaction.ReadInteractionSelectionState();
    const bool bChanged = Holding.ActiveGeneration != RuntimeData.HeldGeneration;
    const bool bAim = Context.Data.Aim.ReadAimState().bIsAiming;
    const bool bPoseActions = Definition && Definition->CharacterMotionSet;
    RuntimeData.MotionSet = MotionConfig(Character, Definition);
    RuntimeData.HeldGeneration = Holding.ActiveGeneration;
    RuntimeData.bHandling = bPoseActions && (Holding.HandAction.IsActive() || Equipment->IsReloading());

    if (bChanged || !Definition || RuntimeData.bHandling || Holding.bVisibilityForced)
    {
        RuntimeData.ShoulderSeconds = 0.0f;
    }
    if (bIsLocal && !RuntimeData.bHandling)
    {
        RuntimeData.ShoulderSeconds = Definition && (ControlData.bFire || ControlData.bFirePressed) && !Holding.bVisibilityForced
            ? (bPoseActions ? 1.15f : 0.55f) : FMath::Max(0.0f, RuntimeData.ShoulderSeconds - Context.DeltaSeconds);
        RuntimeData.bShouldered = Definition && !Holding.bVisibilityForced && (bAim || RuntimeData.ShoulderSeconds > 0.0f);
    }
    else if (RuntimeData.bHandling && Holding.HandAction.IsActive())
    {
        RuntimeData.bShouldered = Holding.HandAction.bShouldered;
    }

    const bool bWantsCrouch = RuntimeData.bHandling ? Character.bIsCrouched : ControlData.bCrouch;
    if (bIsLocal && bWantsCrouch)
    {
        Character.Crouch();
    }
    if (bIsLocal && !bWantsCrouch)
    {
        Character.UnCrouch();
    }

    const bool bFreeFacing = !Definition;
    const bool bMoving = Movement.Velocity.SizeSquared2D() > FMath::Square(8.0f);
    if (bIsLocal)
    {
        const bool bFullInput = MoveIntent.SizeSquared2D() >= FMath::Square(Config.AnalogRunThreshold);
        const bool bCoasting = MoveIntent.IsNearlyZero(0.05f) && bMoving && RuntimeData.bRun;
        RuntimeData.bRun = !bWantsCrouch && !bAim && !RuntimeData.bHandling
            && ((ControlData.bRun && bFullInput) || bCoasting);

        const float CurrentYaw = Character.GetActorRotation().Yaw;
        const float MoveYaw = MoveIntent.IsNearlyZero(0.05f) ? CurrentYaw : MoveIntent.Rotation().Yaw;
        const float TargetYaw = bFreeFacing ? MoveYaw : ControlData.FacingWorld.Yaw;
        const float TurnSpeed = Movement.IsMovingOnGround() ? 18.0f : 6.0f;
        const float Alpha = 1.0f - FMath::Exp(-TurnSpeed * FMath::Max(Context.DeltaSeconds, 0.0f));
        const float Yaw = CurrentYaw + FMath::FindDeltaAngleDegrees(CurrentYaw, TargetYaw) * Alpha;
        Character.SetActorRotation(FRotator(0.0f, FRotator::NormalizeAxis(Yaw), 0.0f));
    }

    const FVector Direction = !MoveIntent.IsNearlyZero(0.05f) ? MoveIntent : Movement.Velocity;
    const float Angle = !bFreeFacing && !Direction.IsNearlyZero()
        ? FMath::FindDeltaAngleDegrees(Character.GetActorRotation().Yaw, Direction.Rotation().Yaw) : 0.0f;
    if (bChanged || FMath::Abs(Angle) < 72.0f || (!bMoving && MoveIntent.IsNearlyZero()))
    {
        RuntimeData.bBackpedal = false;
    }
    if (FMath::Abs(Angle) > 108.0f)
    {
        RuntimeData.bBackpedal = true;
    }

    const auto *Set = RuntimeData.MotionSet.Get();
    if (!ensureMsgf(Set, TEXT("角色缺少运动集")))
    {
        return;
    }

    // 模拟代理只使用已经收到的档位 同一方向的动画和胶囊读取同一个值
    const bool bRaised = RuntimeData.bShouldered;
    const float LifeScale = FMath::Max(Context.Life.MovementSpeedScale, 0.0f);
    Movement.MaxWalkSpeed = TravelSpeed(Set->Strides(false, RuntimeData.bRun, bRaised), Angle, RuntimeData.bBackpedal) * LifeScale;
    Movement.MaxWalkSpeedCrouched = TravelSpeed(Set->Strides(true, false, bRaised), Angle, RuntimeData.bBackpedal) * LifeScale;
    const float Limit = bWantsCrouch || Character.bIsCrouched ? Movement.MaxWalkSpeedCrouched : Movement.MaxWalkSpeed;
    Movement.MinAnalogWalkSpeed = FMath::Min(FMath::Max(Config.MinAnalogWalkSpeed, 0.0f), Limit * 0.30f);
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
    if (!bWantsCrouch && !Character.bIsCrouched && ControlData.bJump && !RuntimeData.bHandling)
    {
        RuntimeData.bJumpRequested = Movement.IsMovingOnGround() && Character.CanJump();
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
