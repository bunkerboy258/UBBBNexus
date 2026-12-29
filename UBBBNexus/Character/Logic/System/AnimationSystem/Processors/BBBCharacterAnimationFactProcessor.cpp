#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterAnimationFactProcessor.h"

#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Config/Aim/BBBAimConfig.h"
#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBCharacterAnimationConfig.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/Context/BBBCharacterAnimationUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterAnimationFactState.h"
#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentDefinition.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimSequence.h"
#include "AnimCharacterMovementLibrary.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBLocomotionAnimSet.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimInstance.h"

namespace
{
constexpr float GroundTraceDistance = 100000.0f;
}

void FBBBCharacterAnimationFactProcessor::Update(
    FBBBCharacterAnimationUpdateContext &Context) const
{
    ABBBCharacter &Character = Context.Character;
    FBBBCharacterRuntimeData &RuntimeData = Context.RuntimeData;
    FBBBCharacterAnimationFactState &FactState = Context.AnimationFactState;

    const UBBBEquipmentAnimInstance* WeaponAnimation = Context.AnimationInstance.TryGetWeaponAnimInstance();
    FactState.bWeaponAnimationBound = WeaponAnimation != nullptr;
    FactState.WeaponFireSequence = WeaponAnimation ? WeaponAnimation->GetFireSequence() : 0;
    FactState.WeaponSecondsSinceFire = WeaponAnimation ? WeaponAnimation->GetTimeSinceLastFireSeconds() : 0.0f;

    // 采集动画事实前确认角色组件和世界对象有效
    UCharacterMovementComponent *Movement = Character.GetCharacterMovement();
    USkeletalMeshComponent *CharacterMesh = Character.GetMesh();
    UWorld *World = Character.GetWorld();
    UCapsuleComponent *Capsule = Character.GetCapsuleComponent();
    if (!Movement || !CharacterMesh || !World || !Capsule)
    {
        return;
    }

    const bool bWasGrounded = FactState.bIsMovingOnGround && !FactState.bIsSliding;
    const FVector LastLocation = FactState.ActorLocation;
    const auto *LastSet = FactState.LocomotionAnimSet.Get();
    const FBBBAimState &AimState = RuntimeData.Aim.ReadAimState();
    UClass* LayerClass = RuntimeData.Animation.ReadAnimationLayerState().LinkedAnimationLayerClass.Get();
    const UBBBAnimInstance* LayerDefaults = LayerClass ? LayerClass->GetDefaultObject<UBBBAnimInstance>() : nullptr;
    FactState.LocomotionAnimSet = LayerDefaults ? LayerDefaults->LocomotionAnimSet.Get() : nullptr;
    FactState.LifePhase = RuntimeData.Life.ReadLifeState().Phase;
    const UBBBItemDefinition *ItemDefinition = Character.GetHeldItemDefinition();
    FactState.ItemType = ItemDefinition ? ItemDefinition->ItemType : EBBBItemType::Misc;
    const ABBBEquipment *Equipment = Character.GetHeldEquipment();
    const UBBBEquipmentDefinition *Definition = IsValid(Equipment) ? Equipment->GetDefinition() : nullptr;
    FactState.EquipmentType = IsValid(Definition) ? Definition->EquipmentType : EBBBEquipmentType::None;
    FactState.CharacterGripPose = IsValid(Definition) ? Definition->CharacterGripPose.Get() : nullptr;
    FactState.CharacterFireGripPose = IsValid(Definition) ? Definition->CharacterFireGripPose.Get() : nullptr;
    FactState.bFire = RuntimeData.Parse.ReadControlState().bFire;
    FactState.RightHandGripRotationOffset = IsValid(Definition) ? Definition->RightHandGripRotationOffset : FRotator::ZeroRotator;
    if (!ensureMsgf(!FactState.RightHandGripRotationOffset.ContainsNaN(), TEXT("[BBB][AnimationFacts] 装备右腕握持旋转必须有限")))
    {
        FactState.RightHandGripRotationOffset = FRotator::ZeroRotator;
    }
    const FBBBAimAnimationConfig &AimConfig = Character.GetCharacterConfig().AimAnimation;

    // 优先使用配置骨骼作为瞄准起点否则使用角色网格位置
    FVector AimOrigin = CharacterMesh->GetComponentLocation() + FVector(0.0f, 0.0f, 50.0f);
    if (!AimConfig.AimIKOriginBoneName.IsNone()
        && CharacterMesh->DoesSocketExist(AimConfig.AimIKOriginBoneName))
    {
        AimOrigin = CharacterMesh->GetSocketLocation(AimConfig.AimIKOriginBoneName);
    }

    const FVector AimTargetWorld = AimState.PoseAimTargetWorld;
    const bool bCanUseAimTarget = !AimTargetWorld.ContainsNaN()
        && !AimOrigin.ContainsNaN()
        && !(AimTargetWorld - AimOrigin).IsNearlyZero();
    const FVector RawAimTargetComponentSpace = bCanUseAimTarget
        ? CharacterMesh->GetComponentTransform().InverseTransformPosition(AimTargetWorld)
        : FVector::ZeroVector;

    float GroundDistance = 0.0f;
    if (!Movement->IsMovingOnGround())
    {
        // 空中状态向下追踪地面距离供动画判断下落高度
        const FVector TraceStart = Character.GetActorLocation();
        const FVector TraceEnd = TraceStart - FVector(
            0.0f,
            0.0f,
            GroundTraceDistance + Capsule->GetScaledCapsuleHalfHeight());
        FCollisionQueryParams QueryParams(
            SCENE_QUERY_STAT(BBBAnimationGroundDistance),
            false,
            &Character);
        FHitResult Hit;

        GroundDistance = -1.0f;
        if (World->LineTraceSingleByChannel(
            Hit,
            TraceStart,
            TraceEnd,
            ECC_Visibility,
            QueryParams))
        {
            GroundDistance = FMath::Max(
                Hit.Distance - Capsule->GetScaledCapsuleHalfHeight(),
                0.0f);
        }
    }

    FactState.bFullBodyPlaying = Context.AnimationInstance.FullBodyMontageContribution
        && Context.AnimationInstance.Montage_IsPlaying(Context.AnimationInstance.FullBodyMontageContribution);
    FactState.bIsAiming = AimState.bIsAiming;
    FactState.AimTargetComponentSpace = RawAimTargetComponentSpace;

    FactState.ActorLocation = Character.GetActorLocation();
    FactState.ActorRotation = Character.GetActorRotation();
    FactState.MeshWorldTransform = CharacterMesh->GetComponentTransform();
    FactState.Velocity = Movement->Velocity;
    UPrimitiveComponent* MovingBase = Movement->IsMovingOnGround()
        ? Cast<UPrimitiveComponent>(Movement->GetMovementBaseObject()) : nullptr;
    FactState.FootBaseTranslationDelta = FVector::ZeroVector;
    if (MovingBase && MovingBase->Mobility == EComponentMobility::Movable)
    {
        const FTransform& BaseTransform = MovingBase->GetComponentTransform();
        if (FactState.LastMovingBase.Get() == MovingBase)
        {
            // 与 CMC 一样使用胶囊底端计算支撑位移 不混入角色自身走位或胶囊中心的摆动
            const FVector SupportPoint = FactState.ActorLocation - FVector::UpVector * Capsule->GetScaledCapsuleHalfHeight();
            const FVector RelativeSupport = BaseTransform.InverseTransformPositionNoScale(SupportPoint);
            const FVector PreviousSupport = FactState.LastMovingBaseTransform.TransformPositionNoScale(RelativeSupport);
            const FVector Delta = SupportPoint - PreviousSupport;
            if (Delta.SizeSquared() <= FMath::Square(200.0))
            {
                const FFindFloorResult& Floor = Movement->CurrentFloor;
                const FVector FloorNormal = Floor.HitResult.ImpactNormal;
                const double ExpectedSlopeRise = Floor.IsWalkableFloor() && FloorNormal.Z > UE_DOUBLE_SMALL_NUMBER
                    ? -(FloorNormal.X * Delta.X + FloorNormal.Y * Delta.Y) / FloorNormal.Z
                    : 0.0;
                // 脚底节点用负水平增量搬运世界脚印 同时从骨盆垂直修正扣除坡面以外的基座升降
                FactState.FootBaseTranslationDelta = FVector(-Delta.X, -Delta.Y, Delta.Z - ExpectedSlopeRise);
            }
        }
        FactState.LastMovingBase = MovingBase;
        FactState.LastMovingBaseTransform = BaseTransform;
    }
    else
    {
        FactState.LastMovingBase.Reset();
    }
    // 移动系统已统一本地采样与还原事实 动画发布不再区分来源
    FactState.Acceleration = RuntimeData.Locomotion.ReadLocomotionState().Acceleration;
    FactState.MovementInput = RuntimeData.Locomotion.ReadLocomotionState().MovementInput;
    FactState.MaxAcceleration = Movement->GetMaxAcceleration();
    FactState.FacingWorld = RuntimeData.Locomotion.ReadLocomotionState().FacingWorld;
    FactState.ControlRotation = Character.GetControlRotation();
    const auto &LocomotionState = RuntimeData.Locomotion.ReadLocomotionState();
    const auto &ControlState = RuntimeData.Parse.ReadControlState();
    // 想跑和正在跑要分开存 例如玩家还按着跑步键但角色已经停下
    FactState.bIsRunning = LocomotionState.bRun;
    FactState.bIsSprinting = LocomotionState.bSprint;
    FactState.bIsSliding = LocomotionState.bSlide;
    FactState.bCrouchRequested = ControlState.bCrouch;
    FactState.bRunRequested = ControlState.bRun;
    FactState.MovementMode = Movement->MovementMode;
    FactState.MaxSpeed = Movement->GetMaxSpeed();
    FactState.GroundDistance = GroundDistance;
    FactState.bIsMovingOnGround = Movement->IsMovingOnGround();
    FactState.bIsCrouching = Movement->IsCrouching();

    // 先扣除移动平台位移 再过滤位置校正产生的距离
    const UBBBLocomotionAnimSet *Set = FactState.LocomotionAnimSet.Get();
    auto &Ground = FactState.Ground;
    const float Delta = Context.WorldState.FrameDeltaSeconds;
    const float Speed = FactState.Velocity.Size2D();
    const FVector Travel = FactState.ActorLocation - LastLocation + FactState.FootBaseTranslationDelta;
    const bool bReset = !bWasGrounded || !FactState.bIsMovingOnGround || FactState.bIsSliding
        || LastSet != Set || !Set || Delta <= 0.0f || Delta > 0.15f
        || Travel.SizeSquared2D() > FMath::Square(15.0f + FMath::Max(Speed, Ground.Speed) * Delta * 1.75f);
    const bool bDriven = FactState.MovementInput.SizeSquared2D() > 0.0025f;
    const FVector Intent = FactState.MovementInput.GetSafeNormal2D();
    const float LastSpeed = Ground.Speed;
    if (bReset)
    {
        Ground = {};
    }

    Ground.bReset = bReset;
    Ground.Travel = bReset ? 0.0f : FMath::Min<float>(Travel.Size2D(), (Speed + LastSpeed) * Delta * 0.75f);
    Ground.Speed = Speed;
    Ground.FireHold = FactState.bHasMuzzle && !FactState.bIsSliding && !FactState.bIsSprinting
        ? (FactState.bFire ? 0.5f : FMath::Max(Ground.FireHold - Delta, 0.0f)) : 0.0f;
    Ground.bDriven = bDriven && (Speed > 2.0f || FactState.Acceleration.SizeSquared2D() > 25.0f);
    Ground.DrivenSeconds = Ground.bDriven ? Ground.DrivenSeconds + Delta : 0.0f;
    if (Ground.bDriven)
    {
        Ground.ReleaseSpeed = Speed;
        Ground.bReleasedRun = FactState.bIsRunning;
        Ground.bReleasedSprint = FactState.bIsSprinting;
        // 空手转身会在急转片段内对准离开方向 不能用转身途中的朝向选择侧移片段
        Ground.InputAngle = ItemDefinition
            ? FMath::FindDeltaAngleDegrees(FactState.ActorRotation.Yaw, Intent.Rotation().Yaw)
            : 0.0f;
    }
    if (Speed > 8.0f || Ground.bDriven)
    {
        Ground.VelocityAngle = Speed > 8.0f
            ? FMath::FindDeltaAngleDegrees(FactState.ActorRotation.Yaw, FactState.Velocity.Rotation().Yaw)
            : Ground.InputAngle;
        Ground.Cardinal = UBBBLocomotionAnimSet::SelectDirection4(Ground.VelocityAngle, Ground.Cardinal, bReset ? 0.0f : 7.0f);
        Ground.Direction = UBBBLocomotionAnimSet::SelectDirection8(Ground.VelocityAngle, Ground.Direction, bReset ? 0.0f : 5.0f);
    }

    const float Alignment = FVector::DotProduct(Intent, FactState.Velocity.GetSafeNormal2D());
    Ground.bReversing = Ground.bDriven && !bReset && Alignment < -0.60f
        && Speed >= FMath::Clamp(FactState.MaxSpeed * 0.32f, 100.0f, 190.0f);
    Ground.StopDistance = 0.0f;
    Ground.PivotDistance = 0.0f;
    if (!Set || !FactState.bIsMovingOnGround || FactState.bIsSliding)
    {
        return;
    }
    if (!Ground.bDriven && Speed > 1.0f)
    {
        Ground.StopDistance = UAnimCharacterMovementLibrary::PredictGroundMovementStopLocation(
            FactState.Velocity, Movement->bUseSeparateBrakingFriction, Movement->BrakingFriction,
            Movement->GroundFriction, Movement->BrakingFrictionFactor, Movement->GetMaxBrakingDeceleration()).Size2D();
    }
    if (Ground.bDriven && Alignment < 0.0f)
    {
        const FVector Drive = Intent * FMath::Max<float>(FactState.Acceleration.Size2D(), FactState.MaxAcceleration * 0.1f);
        Ground.PivotDistance = UAnimCharacterMovementLibrary::PredictGroundMovementPivotLocation(
            Drive, FactState.Velocity, Movement->GroundFriction).Size2D();
    }
}
