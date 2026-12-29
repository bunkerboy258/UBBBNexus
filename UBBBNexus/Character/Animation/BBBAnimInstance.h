#pragma once
#include "BBBWork/UBBBNexus/Item/BBBItemType.h"

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/PoseSnapshot.h"
#include "Animation/AnimExecutionContext.h"
#include "Animation/AnimNodeReference.h"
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
    /** @return 角色身体朝向与目标视角水平夹角是否处于给定前向扇区内 */
    UFUNCTION(BlueprintPure, Category = "Aiming", meta = (BlueprintThreadSafe))
    bool IsFacingWithinAimCone(float MaxAngleDegrees = 75.0f) const;

    /** @return 角色当前是否处于主动移动状态 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsMoving() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->Ground.bDriven;
    }

    /** @return 当前水平移动速度（cm/s） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetSpeed2D() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->Ground.Speed;
    }

    /** @return 相对角色朝向的水平移动角（度，[-180, 180]） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetLocomotionAngle() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->Ground.VelocityAngle;
    }

    /** @return 当前步态是否需要 4 向方向扭曲（8 向实拍自动关闭） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool ShouldUseOrientationWarping() const;

    /** @return 相对当前 4 向循环基准角的残余扭曲角（度，供 OrientationWarping 使用） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetOrientationWarpingAngle() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->OrientationWarpingAngle;
    }

    /** @return 切换循环片段时的支撑脚相位对齐入点时间（秒） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetCycleStartTime() const;

    /** @return 匹配当前地面速度与步态周期的循环播放倍率 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetCyclePlayRate() const;

    /** @return 低速起步 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool GroundToStart() const;

    /** @return 持续移动或打断恢复 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool GroundToCycle() const;

    /** @return 松开移动 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool GroundToStop() const;

    /** @return 原地举枪与收枪是否需要换步 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool GroundToStance() const;

    /**
     * 按站姿和举枪意图选择全身换步
     * @param Context	动画更新上下文
     * @param Node		当前序列求值器
     * @return 无
     */
    UFUNCTION(BlueprintCallable, Category = "Locomotion|Stance", meta = (BlueprintThreadSafe))
    void SetupGroundStance(const FAnimUpdateContext &Context, const FAnimNodeReference &Node);

    /**
     * 更新换步时间
     * @param Context	动画更新上下文
     * @param Node		当前序列求值器
     * @return 无
     */
    UFUNCTION(BlueprintCallable, Category = "Locomotion|Stance", meta = (BlueprintThreadSafe))
    void UpdateGroundStance(const FAnimUpdateContext &Context, const FAnimNodeReference &Node);

    /** @return 结束收步 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool GroundToIdle() const;

    /** @return 快速反向 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool GroundToPivot() const;

    /** @return 播放倍率未覆盖的步幅比例 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetStrideScale() const;

    /** @return 网格局部空间的步幅方向 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    FVector GetStrideDirection() const;

    /** @return 地面脚部约束权重 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    float GetFootPlacementAlpha() const;

    /**
     * 选择起步采样 片段与时间由当前蓝图节点保存
     * @param Context	动画更新上下文
     * @param Node		当前序列求值器
     * @return 无
     */
    UFUNCTION(BlueprintCallable, Category = "Locomotion|Start", meta = (BlueprintThreadSafe))
    void SetupGroundStart(const FAnimUpdateContext &Context, const FAnimNodeReference &Node);

    /**
     * 推进起步采样 片段与时间由当前蓝图节点保存
     * @param Context	动画更新上下文
     * @param Node		当前序列求值器
     * @return 无
     */
    UFUNCTION(BlueprintCallable, Category = "Locomotion|Start", meta = (BlueprintThreadSafe))
    void UpdateGroundStart(const FAnimUpdateContext &Context, const FAnimNodeReference &Node);

    /**
     * 选择急停采样 片段与时间由当前蓝图节点保存
     * @param Context	动画更新上下文
     * @param Node		当前序列求值器
     * @return 无
     */
    UFUNCTION(BlueprintCallable, Category = "Locomotion|Stop", meta = (BlueprintThreadSafe))
    void SetupGroundStop(const FAnimUpdateContext &Context, const FAnimNodeReference &Node);

    /**
     * 推进急停采样 片段与时间由当前蓝图节点保存
     * @param Context	动画更新上下文
     * @param Node		当前序列求值器
     * @return 无
     */
    UFUNCTION(BlueprintCallable, Category = "Locomotion|Stop", meta = (BlueprintThreadSafe))
    void UpdateGroundStop(const FAnimUpdateContext &Context, const FAnimNodeReference &Node);

    /**
     * 选择急转采样 片段与时间由当前蓝图节点保存
     * @param Context	动画更新上下文
     * @param Node		当前序列求值器
     * @return 无
     */
    UFUNCTION(BlueprintCallable, Category = "Locomotion|Pivot", meta = (BlueprintThreadSafe))
    void SetupGroundPivot(const FAnimUpdateContext &Context, const FAnimNodeReference &Node);

    /**
     * 推进急转采样 片段与时间由当前蓝图节点保存
     * @param Context	动画更新上下文
     * @param Node		当前序列求值器
     * @return 无
     */
    UFUNCTION(BlueprintCallable, Category = "Locomotion|Pivot", meta = (BlueprintThreadSafe))
    void UpdateGroundPivot(const FAnimUpdateContext &Context, const FAnimNodeReference &Node);

    /** @return 指定子状态机当前处于目标叶状态且其非循环序列即将播完或达到上限时长 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsNestedStateSequenceNearlyDone(
        FName MachineName,
        FName StateName,
        float RemainingThreshold = 0.18f,
        float MaxElapsedSeconds = 0.0f) const;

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

    /** @return 起步播放序列（按进入移动瞬间方向锁存） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectStartSequence() const;

    /** @return 单路循环移动播放序列（8 向优先，无斜向时自动退回 4 向） */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    UAnimSequence *SelectCycleSequence() const;

    /** @return 当前是否处于持枪射击或瞄准的有效朝向 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    bool IsWeaponReady() const;

    /** @return 当前是否应使用战斗抵肩瞄准动画（瞄准中或非冲刺开火及其 0.5s 停留期） */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    bool IsCombatAimPose() const;

    /** @return 停步播放序列（按停止瞬间方向与步相锁存） */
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

    /** 本帧引擎移动模式 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    TEnumAsByte<EMovementMode> SourceMovementMode = MOVE_None;

    /** 当前移动模式在本帧使用的速度上限 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    float SourceMaxSpeed = 0.0f;

    /** 本帧是否在地面移动 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    bool bSourceMovingOnGround = false;

    /** 本帧是否处于蹲伏 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Animation|Facts")
    bool bSourceCrouching = false;

protected:
    /** 工作线程更新纯状态机运动派生状态 */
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
        return !IsSprinting();
    }

    /** @return 角色动画层是否处于站立冲刺档位 仅实际速度上限满足冲刺步幅时进入 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsSprinting() const
    {
        const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
        return Main->bSourceSprinting && !Main->bSourceCrouching;
    }

    /** @return 角色是否处于站立跑步或冲刺档位 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsRunningOrSprinting() const
    {
        return IsRunning() || IsSprinting();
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

    /** 短按也要让抬枪动作完成 连按时保持同一姿势 */
    float FirePoseRemaining = 0.0f;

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

    /** 地面运动事实由动画系统一次发布 */
    FBBBGroundMotion Ground;
    float GetCycleReferenceSpeed() const;
    bool IsRightFootUp() const;
    UAnimSequence *SelectPivotSequence() const;

    /** @return 当前站姿对应的举枪或收枪片段 */
    UAnimSequence *SelectStanceSequence() const;

    /** @return 当前地面状态正在求值的片段 */
    const UAnimationAsset *GroundAsset() const;

    bool bPreviousSliding = false;
    float OrientationWarpingAngle = 0.0f;
    float AimOffsetYaw = 0.0f;
    float AimOffsetPitch = 0.0f;
    float AimOffsetAlpha = 0.0f;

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
