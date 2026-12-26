#pragma once
#include "BBBWork/UBBBNexus/Item/BBBItemType.h"

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/PoseSnapshot.h"
#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBLocomotionAnimSet.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/DomainData/Definitions/BBBCharacterPhysicalPhase.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterAnimationFactState.h"
#include "BBBAnimInstance.generated.h"

class FBBBCharacterAnimationActionProcessor;
class FBBBCharacterAnimationLayerProcessor;
class FBBBCharacterAnimationMontageProcessor;
class FBBBCharacterAnimationSystem;
struct FBBBCharacterRecoilState;
struct FBBBCharacterWeaponHandlingState;
class UBBBEquipmentAnimInstance;
class UBBBLocomotionAnimSet;
class UAimOffsetBlendSpace;
class UAnimMontage;
class UAnimSequence;

namespace BBBCharacterMontageSlots
{
    inline const FName FullBody(TEXT("FullBody"));
    inline const FName UpperBody(TEXT("UpperBody"));
    inline const FName FullBodyAdditivePreAim(TEXT("FullBodyAdditivePreAim"));
    inline const FName UpperBodyAdditive(TEXT("UpperBodyAdditive"));
    inline const FName AdditiveHitReact(TEXT("AdditiveHitReact"));
}

/** 角色动画事实快照 蓝图读取与已批准蒙太奇执行入口 */
UCLASS()
class ABBB_EVAC_API UBBBAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

    friend class FBBBCharacterAnimationActionProcessor;
    friend class FBBBCharacterAnimationLayerProcessor;
    friend class FBBBCharacterAnimationMontageProcessor;
    friend class FBBBCharacterAnimationSystem;
    friend class FBBBCharacterLifeAnimationProcessor;
    friend class FBBBCharacterAnimationFactProcessor;
    friend class FBBBCharacterGetUpAnimationProcessor;

public:
    /** @return 本次快照是否为地面静止瞄准 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsStationaryAim() const;

    /** @return 当前是否处于自由朝向移动模式（非瞄准且非开火时随移动方向转向） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsOrientToMovement() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->bSourceOrientToMovement;
    }

    /** @return 当前是否处于视角扫射朝向模式（瞄准或开火时面向视角） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsStrafeFacing() const
    {
        return !IsOrientToMovement();
    }

    /** @return 角色身体朝向与目标视角水平夹角是否处于给定前向扇区内 */
    UFUNCTION(BlueprintPure, Category = "Aiming", meta = (BlueprintThreadSafe))
    bool IsFacingWithinAimCone(float MaxAngleDegrees = 75.0f) const;

    /** @return 角色当前是否处于主动移动状态 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsMoving() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->bIsMoving;
    }

    /** @return 当前水平移动速度（cm/s） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetSpeed2D() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->Speed2D;
    }

    /** @return 相对角色朝向的水平移动角（度，[-180, 180]） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetLocomotionAngle() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->LocomotionAngle;
    }

    /** @return 相对当前选定循环片段基准角的残余扭曲角（度，供 OrientationWarping 使用） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetOrientationWarpingAngle() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->OrientationWarpingAngle;
    }

    /** @return 匹配当前速度与步态基准速度的循环播放倍率 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetCyclePlayRate() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->CyclePlayRate;
    }

    /** @return 静止扫射态视角偏角超过阈值时请求原地转身 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool ShouldTurnInPlace() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->bShouldTurnInPlace;
    }

    /** @return 移动中输入急剧反向时请求折返急停 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool ShouldPivot() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->bShouldPivot;
    }

    /** @return 是否处于起跳上升阶段 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsJumpingUp() const
    {
        const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
        return !Main->bSourceMovingOnGround && Main->SourceVelocity.Z > 80.0f;
    }

    /** @return 瞄准偏移水平角 [-90, 90] */
    UFUNCTION(BlueprintPure, Category = "Aiming", meta = (BlueprintThreadSafe))
    float GetAimOffsetYaw() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->AimOffsetYaw;
    }

    /** @return 瞄准偏移俯仰角 [-90, 90] */
    UFUNCTION(BlueprintPure, Category = "Aiming", meta = (BlueprintThreadSafe))
    float GetAimOffsetPitch() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->AimOffsetPitch;
    }

    /** @return 瞄准偏移叠加权重 [0, 1] */
    UFUNCTION(BlueprintPure, Category = "Aiming", meta = (BlueprintThreadSafe))
    float GetAimOffsetAlpha() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->AimOffsetAlpha;
    }

    /** @return 当前动画层的 9 向瞄准偏移资产 */
    UFUNCTION(BlueprintPure, Category = "Aiming", meta = (BlueprintThreadSafe))
    UAimOffsetBlendSpace *GetCurrentAimOffset() const;

    /** @return 待机状态播放序列（站立/瞄准/蹲伏） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectIdleSequence() const;

    /** @return 原地转身播放序列（90/180 左右，按状态锁存） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectTurnInPlaceSequence() const;

    /** @return 起步播放序列（按进入移动瞬间方向锁存） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectStartSequence() const;

    /** @return 循环移动播放序列（自由朝向前向 / 扫射 8 向 / 蹲伏 4 向 / 冲刺） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectCycleSequence() const;

    /** @return 折返急停播放序列（按触发瞬间方向锁存） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectPivotSequence() const;

    /** @return 停步播放序列（按停止瞬间方向锁存） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectStopSequence() const;

    /** @return 起跳动画序列 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectJumpStartSequence() const;

    /** @return 滞空下落循环序列 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectFallLoopSequence() const;

    /** @return 落地缓冲序列 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectLandSequence() const;

    /** @return 滑铲进入序列（按进入瞬间锁存） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectSlideEntrySequence() const;

    /** @return 滑铲循环序列 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectSlideLoopSequence() const;

    /** @return 滑铲退出序列（按退出瞬间蹲伏与速度/步态锁存） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectSlideExitSequence() const;

    /**
     * @param Current        刷新后的速度
     * @param Previous       刷新前缓存的速度
     * @param DeltaTime      本次动画更新时间
     * @return 按本次采样间隔换算的世界加速度
     */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    static FVector CalculateVelocityAcceleration(FVector Current, FVector Previous, double DeltaTime);

    /**
     * @param Landing        落地前缓存的速度
     * @param Threshold      重落地垂直速度阈值
     * @param bHeavy         选择重落地或轻落地
     * @return 落地速度是否属于指定区间
     */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    static bool MatchesLandingSpeed(FVector Landing, double Threshold, bool bHeavy);

    /** @return 本帧是否已绑定武器动画实例 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    bool HasBoundWeaponAnimation() const { return GetBBBMainAnimInstanceThreadSafe()->bWeaponAnimationBound; }

    /** @return 本帧绑定武器的开火序号 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    int32 GetPublishedFireSequence() const { return GetBBBMainAnimInstanceThreadSafe()->PublishedFireSequence; }

    /** @return 本帧武器距最近一次开火的秒数 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    float GetPublishedSecondsSinceFire() const { return GetBBBMainAnimInstanceThreadSafe()->PublishedSecondsSinceFire; }

    /** 当前全身物理控制阶段 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    EBBBCharacterPhysicalPhase SourcePhysicalPhase = EBBBCharacterPhysicalPhase::Animated;
    /** 退出物理时的姿态 用于起身蒙太奇的源姿态 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FPoseSnapshot SourceRecoveryPose;
    /** 起身淡入是否仍使用退出物理姿态 */
    bool bSourceUseRecoveryPose = false;
    /** @return 是否仍从布娃娃姿态淡入起身 */
    UFUNCTION(BlueprintPure, Category = "Animation|Facts", meta = (BlueprintThreadSafe))
    bool IsRecoveringFromRagdoll() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->bSourceUseRecoveryPose;
    }
    /** 当前动画层提供的纯状态机运动资产集 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion", meta = (DisplayName = "运动动画资产集"))
    TObjectPtr<UBBBLocomotionAnimSet> LocomotionAnimSet = nullptr;

    /** 已链接动画层的运动动画资产集只读快照 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    TObjectPtr<const UBBBLocomotionAnimSet> SourceLocomotionAnimSet = nullptr;

    /** 本帧生命阶段 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    EBBBCharacterLifePhase SourceLifePhase = EBBBCharacterLifePhase::Alive;



    /** @return 实际持有装备的类型快照是否为步枪 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    bool IsRifle() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->SourceEquipmentType == EBBBEquipmentType::Rifle;
    }



    /** @return 当前动画层配置的手雷投掷动作 */
    UFUNCTION(BlueprintImplementableEvent, BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    UAnimMontage *SelectGrenadeThrowMontage() const;

    /** @return 当前骨骼网格体上的 BBB 主动画实例 主实例自身调用时返回自身 */
    UFUNCTION(BlueprintPure, Category = "Animation|Facts", meta = (BlueprintThreadSafe))
    UBBBAnimInstance *GetBBBMainAnimInstanceThreadSafe() const;

    /** 本帧角色世界位置 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FVector SourceActorLocation = FVector::ZeroVector;

    /** 本帧角色世界旋转 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FRotator SourceActorRotation = FRotator::ZeroRotator;

    /** 本帧骨骼网格组件的世界变换 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FTransform SourceMeshWorldTransform = FTransform::Identity;

    /** 本帧角色世界速度 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FVector SourceVelocity = FVector::ZeroVector;

    /** 移动组件上一次更新后的世界速度 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FVector SourceLastUpdateVelocity = FVector::ZeroVector;

    /** 世界脚印的水平回移与移动基座的垂直骨盆补偿 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FVector SourceFootBaseTranslationDelta = FVector::ZeroVector;

    /** 本帧角色世界加速度 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FVector SourceAcceleration = FVector::ZeroVector;

    /** 移动组件当前允许的最大加速度 与当前输入幅度无关 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    float SourceMaxAcceleration = 0.0f;

    /** 已解析的世界朝向输入 镜像读取已经还原的角色朝向 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FRotator SourceFacingWorld = FRotator::ZeroRotator;

    /** 引擎控制器当前的完整观察旋转 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FRotator SourceControlRotation = FRotator::ZeroRotator;

    /** 本帧已解析的持续移动输入 根运动期间仍保留输入意图 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FVector SourceMovementInput = FVector::ZeroVector;

    /** 移动输入方向附近的第一处阻挡面世界法线 未命中时为零 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FVector SourceBlockingSurfaceNormal = FVector::ZeroVector;

    /** 沿第一阻挡面移动时附近的第二处阻挡面世界法线 未命中时为零 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    FVector SourceSecondaryBlockingSurfaceNormal = FVector::ZeroVector;


    /** 本帧引擎移动模式 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    TEnumAsByte<EMovementMode> SourceMovementMode = MOVE_None;

    /** 本帧地面摩擦力 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    float SourceGroundFriction = 0.0f;

    /** 本帧制动摩擦力 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    float SourceBrakingFriction = 0.0f;

    /** 本帧制动摩擦系数 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    float SourceBrakingFrictionFactor = 0.0f;

    /** 本帧行走制动减速度 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    float SourceBrakingDecelerationWalking = 0.0f;

    /** 当前移动模式在本帧使用的速度上限 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    float SourceMaxSpeed = 0.0f;

    /** 移动组件制动积分使用的子步间隔 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    float SourceBrakingSubStepTime = 0.0f;

    /** 是否使用独立制动摩擦力 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    bool bSourceUseSeparateBrakingFriction = false;

    /** 本帧重力加速度 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    float SourceGravityZ = 0.0f;

    /** 本帧是否在地面移动 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    bool bSourceMovingOnGround = false;

    /** 本帧是否处于蹲伏 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    bool bSourceCrouching = false;

    /** 本帧是否处于自由朝向移动模式 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    bool bSourceOrientToMovement = true;

protected:
    /** 工作线程更新躯干倾斜平滑量 */
    virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;

public:

    /** @return 角色动画层是否处于站立步行档位 受实际速度上限降档约束 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsWalking() const
    {
        const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
        return !Main->bSourceCrouching && !IsRunning() && !IsSprinting();
    }

    /** @return 角色动画层是否处于站立跑步档位 低移速倍率武器冲刺时自动降档至跑步 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsRunning() const
    {
        const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
        if (Main->bSourceCrouching || (!Main->bSourceRunning && !Main->bSourceSprinting))
        {
            return false;
        }
        return !IsSprinting() && Main->SourceMaxSpeed >= 320.0f;
    }

    /** @return 角色动画层是否处于站立冲刺档位 仅实际速度上限满足冲刺步幅时进入 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsSprinting() const
    {
        const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
        return Main->bSourceSprinting && !Main->bSourceCrouching && Main->SourceMaxSpeed >= 580.0f;
    }

    /** @return 角色是否处于站立跑步或冲刺档位 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsRunningOrSprinting() const
    {
        return IsRunning() || IsSprinting();
    }

    /** @return 平滑后的横向压弯倾斜角 范围 [-20, 20] 匹配 BS_MM_Rifle_Jog_Leans */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetLeanAngle() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->LeanAngle;
    }

    /** @return 当前躯干倾斜叠加权重 [0, 1] */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetLeanAlpha() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->LeanAlpha;
    }

    /** @return 角色是否正在滑铲 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsSliding() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->bSourceSliding;
    }

    /** @return 玩家是否持续请求蹲伏 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool WantsCrouch() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->bSourceCrouchRequested;
    }

    /** @return 玩家是否持续请求跑步 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool WantsRun() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->bSourceRunRequested;
    }

    /** @return 玩家是否具有瞄准意图 */
    UFUNCTION(BlueprintPure, Category = "Aiming", meta = (BlueprintThreadSafe))
    bool IsAiming() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->bSourceAiming;
    }

    /** @return 组件空间的瞄准目标点 */
    UFUNCTION(BlueprintPure, Category = "Aiming", meta = (BlueprintThreadSafe))
    FVector GetAimTargetComponentSpace() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->SourceAimTargetComponentSpace;
    }

    /** @return 动画 Processor 已发布的后坐力姿势角 X 向上 Y 向右 单位为度 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    FVector2D GetRecoilAngles() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->SourceRecoilAngles;
    }


    /**
     * 读取主动画实例曲线供关联层内部计算权重
     * @param CurveName	主实例已求值的曲线名
     * @return 与主图读取相同来源的曲线值 缺少曲线时为零
     */
    UFUNCTION(BlueprintPure, Category = "Animation|Facts", meta = (BlueprintThreadSafe))
    float GetMainAnimationCurveValue(FName CurveName) const
    {
        return GetBBBMainAnimInstanceThreadSafe()->GetCurveValue(CurveName);
    }

    /** @return 当前装备的实际武器动画实例 链接层自动读取主实例绑定 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    UBBBEquipmentAnimInstance *TryGetWeaponAnimInstance() const;

    /** @return 当前装备的角色双手握姿快照 未配置或空手时返回空 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    UAnimSequence *GetCharacterGripPose() const;

    /** @return 当前装备的开火手指握姿 未制作时使用同装备的未开火握姿 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    UAnimSequence *GetCharacterFireGripPose() const
    {
        const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
        return Main->SourceCharacterFireGripPose ? Main->SourceCharacterFireGripPose.Get() : Main->SourceCharacterGripPose.Get();
    }

    /** @return 已有开火输入的角色表现快照 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    bool HasFireIntent() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->bSourceFire;
    }

    /** @return 当前装备在右前臂空间的右腕增量 保留动作原始旋转 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    FRotator GetRightHandGripRotationOffset() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->SourceRightHandGripRotationOffset;
    }

    /** @return 当前装备是否具有非零右腕校准 独立于手指握姿抑制曲线 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    bool HasRightHandGripRotationOffset() const
    {
        const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
        return Main->SourceEquipmentType != EBBBEquipmentType::None
            && !Main->SourceRightHandGripRotationOffset.IsNearlyZero();
    }

    /** @return 枪口在角色 hand_r 骨骼空间中的快照变换 获取失败时返回单位变换 */
    UFUNCTION(BlueprintPure, Category = "Aiming", meta = (BlueprintThreadSafe))
    FTransform TryGetMuzzleTransformHandRSpace() const;

    /** @return 本帧是否具有有效枪口 只读取已发布的动画事实 */
    UFUNCTION(BlueprintPure, Category = "Aiming", meta = (BlueprintThreadSafe))
    bool HasMuzzle() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->bSourceHasMuzzle;
    }

    /** @return 左手目标在右手骨骼空间中的位置 未装备时返回零向量 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    FVector GetLeftHandIKPosition() const;

    /** @return 左手目标相对右手骨骼的旋转 未装备时返回零旋转 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    FRotator GetLeftHandIKRotation() const;

    /** @return 武器左手目标是否有效 未装备时返回 false */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    bool HasLeftHandIKTarget() const;



    /** 角色胶囊体底部到地面的距离 供动画属性存取节点直接读取 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    float GroundDistance = 0.0f;

public:
    /** @return 当前主手的静态物品类别 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    EBBBItemType GetItemType() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->SourceItemType;
    }

    /** @return 后坐力与摇摆合成角度 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    FVector2D GetWeaponPoseOffsetAngles() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->SourceWeaponPoseOffsetAngles;
    }

    /** @return 瞄准跟随速度 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    float GetWeaponAimFollowSpeed() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->SourceWeaponAimFollowSpeed;
    }

    /** @return 当前装备的瞄准最小求解距离 单位厘米 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    float GetMinTargetDistance() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->SourceMinTargetDistance;
    }

    /** @return 后向震动强度 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    float GetWeaponBackwardRecoilStrength() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->SourceWeaponBackwardRecoilStrength;
    }

    /** @return 装备提供的震动动画 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    UAnimSequence * GetWeaponRecoilAnimation() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->SourceWeaponRecoilAnimation;
    }

private:
    /** 动画领域后坐力结果快照 */
    FVector2D SourceRecoilAngles = FVector2D::ZeroVector;
    /** 后坐力与摇摆合成角度的发布快照 */
    UPROPERTY(Transient)
    FVector2D SourceWeaponPoseOffsetAngles = FVector2D::ZeroVector;
    /** 瞄准跟随速度的发布快照 */
    UPROPERTY(Transient)
    float SourceWeaponAimFollowSpeed = 18.0f;
    /** 已发布的瞄准最小求解距离 */
    float SourceMinTargetDistance = 120.0f;
    /** 后向震动强度的发布快照 */
    UPROPERTY(Transient)
    float SourceWeaponBackwardRecoilStrength = 0.0f;
    /** 装备提供的震动动画的发布快照 */
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> SourceWeaponRecoilAnimation = nullptr;
    /** 实际物品类别的动画快照 */
    EBBBItemType SourceItemType = EBBBItemType::Misc;

    /** 由角色动画系统发布的实际装备类别 */
    UPROPERTY(Transient)
    EBBBEquipmentType SourceEquipmentType = EBBBEquipmentType::None;

    /** 由角色动画系统统一发布的双手握姿引用 */
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> SourceCharacterGripPose = nullptr;

    /** 角色动画系统发布的开火手指姿势 */
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> SourceCharacterFireGripPose = nullptr;

    /** 角色动画系统发布的已有开火输入快照 */
    bool bSourceFire = false;

    /** 角色动画系统发布的父骨骼空间右腕旋转增量 */
    UPROPERTY(Transient)
    FRotator SourceRightHandGripRotationOffset = FRotator::ZeroRotator;

    /**
     * 绑定装备实际使用的武器动画实例
     * @param InWeaponAnimInstance 武器动画实例 卸下时传入空
     * @return 无
     */
    void BindWeaponAnimInstance(UBBBEquipmentAnimInstance *InWeaponAnimInstance);

    /** 最近一次动画事实发布时绑定武器的开火序号 */
    int32 PublishedFireSequence = 0;
    /** 最近一次动画事实发布时距开火的秒数 */
    float PublishedSecondsSinceFire = 0.0f;
    /** 最近一次动画事实发布时是否已绑定武器 */
    bool bWeaponAnimationBound = false;

    /**
     * 提交移动完成后的角色事实快照
     * @param FactState 新事实状态
     * @param RecoilState 后坐力段结果
     * @param HandlingState 持枪动画领域结果
     * @return 无
     */
    void PublishAnimationFacts(const FBBBCharacterAnimationFactState &FactState,
        const FBBBCharacterRecoilState &RecoilState, const FBBBCharacterWeaponHandlingState &HandlingState);

    /** @return 全部固定槽位蒙太奇贡献 */
    TStaticArray<TObjectPtr<UAnimMontage> *, 5> GetMontageContributions();

    /** @return 全部固定槽位蒙太奇贡献 */
    TStaticArray<const TObjectPtr<UAnimMontage> *, 5> GetMontageContributions() const;

    /**
     * 查找固定槽位蒙太奇贡献
     * @param SlotName 槽位名称
     * @return 对应贡献 未识别时返回空
     */
    TObjectPtr<UAnimMontage> *FindMontageContribution(FName SlotName);

    /**
     * 查找固定槽位蒙太奇贡献
     * @param SlotName 槽位名称
     * @return 对应贡献 未识别时返回空
     */
    const TObjectPtr<UAnimMontage> *FindMontageContribution(FName SlotName) const;

    /**
     * 注册已经批准的固定槽位蒙太奇贡献
     * @param SlotName 槽位名称
     * @param Montage 蒙太奇
     * @return 是否成功注册
     */
    bool RegisterMontageContribution(FName SlotName, UAnimMontage *Montage);

    /** 清除全部固定槽位蒙太奇贡献 */
    void ClearMontageContributions();

    /** 清除已经结束播放的固定槽位蒙太奇贡献 */
    void UpdateMontageContributions();

    UPROPERTY(Transient)
    bool bSourceRunning = false;

    UPROPERTY(Transient)
    bool bSourceSprinting = false;

    /** 平滑后的横向压弯倾斜角 单位度 范围 [-20, 20] */
    float LeanAngle = 0.0f;

    /** 平滑后的躯干倾斜叠加权重 */
    float LeanAlpha = 0.0f;

    /** 上一帧水平速度 用于计算帧间加速度 */
    FVector PreviousPlanarVelocity = FVector::ZeroVector;

    /** 是否已初始化倾斜采样基准 */
    bool bLeanInitialized = false;

    /** 纯状态机工作线程派生运动状态 */
    float Speed2D = 0.0f;
    bool bIsMoving = false;
    bool bPreviousMoving = false;
    bool bPreviousSliding = false;
    bool bPreviousTurnInPlace = false;
    bool bPreviousPivot = false;
    bool bShouldTurnInPlace = false;
    bool bShouldPivot = false;
    bool bSlideUseRightFoot = false;
    float LocomotionAngle = 0.0f;
    float LastLocomotionAngle = 0.0f;
    float InputAngle = 0.0f;
    float OrientationWarpingAngle = 0.0f;
    float CyclePlayRate = 1.0f;
    float AimOffsetYaw = 0.0f;
    float AimOffsetPitch = 0.0f;
    float AimOffsetAlpha = 0.0f;
    EBBBLocomotionDirection8 Direction8 = EBBBLocomotionDirection8::Forward;
    EBBBLocomotionDirection4 Direction4 = EBBBLocomotionDirection4::Forward;

    /** 一次性状态进入瞬间锁存序列（避免播放中因微小抖动切段） */
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> LatchedTurnInPlaceSequence = nullptr;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> LatchedStartSequence = nullptr;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> LatchedPivotSequence = nullptr;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> LatchedStopSequence = nullptr;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> LatchedSlideEntrySequence = nullptr;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> LatchedSlideExitSequence = nullptr;

    UPROPERTY(Transient)
    bool bSourceSliding = false;
    bool bSourceCrouchRequested = false;
    bool bSourceRunRequested = false;

    UPROPERTY(Transient)
    bool bSourceAiming = false;

    UPROPERTY(Transient)
    FVector SourceAimTargetComponentSpace = FVector::ZeroVector;

    /** 动画系统统一发布的枪口骨骼空间变换 */
    UPROPERTY(Transient)
    FTransform SourceMuzzleTransformHandRSpace = FTransform::Identity;

    /** 动画系统统一发布的枪口获取结果 */
    UPROPERTY(Transient)
    bool bSourceHasMuzzle = false;

    /** 当前主手武器实际使用的动画实例 */
    UPROPERTY(Transient)
    TWeakObjectPtr<UBBBEquipmentAnimInstance> WeaponAnimInstance;

    UPROPERTY(Transient)
    TObjectPtr<UAnimMontage> FullBodyMontageContribution = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimMontage> UpperBodyMontageContribution = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimMontage> FullBodyAdditivePreAimMontageContribution = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimMontage> UpperBodyAdditiveMontageContribution = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UAnimMontage> AdditiveHitReactMontageContribution = nullptr;

};
