#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterRecoilState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterWeaponHandlingState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "BBBWork/UBBBNexus/Notify/Character/Display/BBBCharacterEarlyTransitionAnimNotifyState.h"
#include "PoseSearch/PoseSearchResult.h"
#include "PoseSearch/PoseSearchAnimNotifies.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "PoseSearch/PoseSearchSchema.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Animation/AnimNode_StateMachine.h"
#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBLocomotionDatabaseSet.h"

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

FName UBBBAnimInstance::GetStateMachineCurrentStateName(const FName MachineName) const
{
    if (const FAnimNode_StateMachine *Machine = GetStateMachineInstanceFromName(MachineName))
    {
        return Machine->GetCurrentStateName();
    }
    return NAME_None;
}

void UBBBAnimInstance::CollectStateMachineDatabases(
    const FName StateName,
    const float Speed2D,
    const bool bIsStarting,
    const bool bIsPivoting,
    const bool bShouldTurnInPlace,
    const bool bShouldSpinTransition,
    const bool bJustLandedLight,
    const bool bJustLandedHeavy,
    const float TimeToLand,
    TArray<UPoseSearchDatabase *> &OutDatabases) const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    if (!Main || !Main->SourceLocomotionDatabaseSet)
    {
        OutDatabases.Reset();
        return;
    }

    Main->SourceLocomotionDatabaseSet->CollectDatabasesForState(
        StateName,
        Speed2D,
        Main->bSourceAiming || Main->bSourceFire,
        bIsStarting,
        bIsPivoting,
        bShouldTurnInPlace,
        bShouldSpinTransition,
        bJustLandedLight,
        bJustLandedHeavy,
        TimeToLand,
        OutDatabases);
}

FVector UBBBAnimInstance::CalculateVelocityAcceleration(FVector Current, FVector Previous, double DeltaTime)
{
    return (Current - Previous) / FMath::Max(DeltaTime, 0.001);
}

void UBBBAnimInstance::HandleLocomotionTrajectoryWorldCollisions(
    const FTransformTrajectory &InTrajectory,
    const float FloorCollisionsOffset,
    FTransformTrajectory &OutTrajectory,
    FPoseSearchTrajectory_WorldCollisionResults &OutCollisionResult) const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    OutTrajectory = InTrajectory;
    OutCollisionResult = FPoseSearchTrajectory_WorldCollisionResults{};

    if (!Main || OutTrajectory.Samples.IsEmpty())
    {
        return;
    }

    // 地面态沿用引擎地面碰撞贴合，并将越障高度收紧至接近台阶高度，避免贴近高平台边沿时把未来轨迹拉到平台顶面
    if (Main->bSourceMovingOnGround)
    {
        TArray<AActor *> IgnoredActors;
        UPoseSearchTrajectoryLibrary::HandleTransformTrajectoryWorldCollisions(
            Main,
            Main,
            InTrajectory,
            true,
            FloorCollisionsOffset,
            OutTrajectory,
            OutCollisionResult,
            UEngineTypes::ConvertToTraceType(ECC_Visibility),
            false,
            IgnoredActors,
            EDrawDebugTrace::None,
            true,
            50.0f);
        return;
    }

    // 空中态按实际竖直初速度与重力保持连续抛物线轨迹，并同步分段检测可行走着地面计算精确 TimeToLand 与 LandSpeed
    // 空中阶段绝不把未来样本 Z 拍平到地面高度，避免 PoseSearch 在下落中误选起跳前地面直立帧
    TArray<FTransformTrajectorySample> &Samples = OutTrajectory.Samples;
    const float LastTime = Samples.Last().TimeInSeconds;
    OutCollisionResult.TimeToLand = FMath::Max(LastTime, 0.0f);

    const float GravityZ = FMath::IsNearlyZero(Main->SourceGravityZ) ? -980.0f : Main->SourceGravityZ;
    const float InitialVelocityZ = static_cast<float>(Main->SourceVelocity.Z);
    const FTransformTrajectorySample OriginSample = OutTrajectory.GetSampleAtTime(0.0f);
    const double OriginZ = OriginSample.Position.Z;

    const AActor *Owner = Main->GetOwningActor();
    const UWorld *World = Owner ? Owner->GetWorld() : Main->GetWorld();
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BBBAirborneTrajectoryCollision), false);
    if (Owner)
    {
        QueryParams.AddIgnoredActor(Owner);
    }

    bool bLanded = false;
    FVector PrevPos = OriginSample.Position;
    float PrevTime = 0.0f;

    for (FTransformTrajectorySample &Sample : Samples)
    {
        if (Sample.TimeInSeconds <= 0.0f)
        {
            continue;
        }

        const float Time = Sample.TimeInSeconds;
        const double BallisticZ = OriginZ
            + static_cast<double>(InitialVelocityZ) * static_cast<double>(Time)
            + 0.5 * static_cast<double>(GravityZ) * static_cast<double>(Time) * static_cast<double>(Time);
        const FVector CurrPos(Sample.Position.X, Sample.Position.Y, BallisticZ);

        // 仅在抛物线实际下落段上检测首个可行走着地面，用来提供精确落地倒计时与落地速度
        if (!bLanded && World && FloorCollisionsOffset > 0.0f && CurrPos.Z < PrevPos.Z)
        {
            FHitResult Hit;
            if (World->LineTraceSingleByChannel(Hit, PrevPos, CurrPos, ECC_Visibility, QueryParams)
                && Hit.bBlockingHit
                && !Hit.bStartPenetrating
                && Hit.ImpactNormal.Z >= 0.5f)
            {
                bLanded = true;
                OutCollisionResult.TimeToLand = FMath::Lerp(PrevTime, Time, Hit.Time);
            }
        }

        Sample.Position = CurrPos;
        PrevPos = CurrPos;
        PrevTime = Time;
    }

    OutCollisionResult.LandSpeed = InitialVelocityZ + GravityZ * OutCollisionResult.TimeToLand;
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

bool UBBBAnimInstance::ShouldContinueMatchedTransition(
    const FMotionMatchingAnimNodeReference &Node,
    const UPoseSearchDatabase *Database)
{
    FPoseSearchBlueprintResult Match;
    bool bValid = false;
    UMotionMatchingAnimNodeLibrary::GetMotionMatchingSearchResult(Node, Match, bValid);
    const UAnimSequenceBase *Sequence = Cast<UAnimSequenceBase>(Match.SelectedAnim);
    if (!bValid || !Database || Match.SelectedDatabase != Database || !Sequence)
    {
        return false;
    }
    const float EndTime = Sequence->GetPlayLength();
    const float SearchSample = 1.0f / FMath::Max(Database->Schema ? Database->Schema->SampleRate : 30, 1);
    float EarlyTime = EndTime;
    float TailExclusionTime = EndTime;
    float BlockTime = EndTime;
    for (const FAnimNotifyEvent &Event : Sequence->Notifies)
    {
        if (Cast<UBBBCharacterEarlyTransitionAnimNotifyState>(Event.NotifyStateClass))
        {
            EarlyTime = FMath::Min(EarlyTime, Event.GetTriggerTime());
        }
        else if (Cast<UAnimNotifyState_PoseSearchExcludeFromDatabase>(Event.NotifyStateClass)
            && Event.GetEndTriggerTime() >= EndTime - SearchSample)
        {
            TailExclusionTime = FMath::Min(TailExclusionTime, Event.GetTriggerTime());
        }
        else if (Cast<UAnimNotifyState_PoseSearchBlockTransition>(Event.NotifyStateClass))
        {
            BlockTime = FMath::Min(BlockTime, Event.GetTriggerTime());
        }
    }
    if (EarlyTime < EndTime)
    {
        return Match.SelectedTime < EarlyTime;
    }
    if (TailExclusionTime < EndTime)
    {
        // 候选库会把末尾排除区间之前的最后采样点判作边界 提前交回普通库以免重选退出片段
        return Match.SelectedTime + SearchSample * 2.0f < TailExclusionTime;
    }
    return Match.SelectedTime < BlockTime;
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
    SourceLocomotionDatabaseSet = FactState.LocomotionDatabaseSet;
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
