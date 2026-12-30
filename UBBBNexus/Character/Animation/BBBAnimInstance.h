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

/** 姿势选择的动作类型 不参与玩法或网络 */
UENUM(BlueprintType)
enum class EBBBMotionPhase : uint8
{
    /** 待机 */
    Idle,
    /** 起步 */
    Start,
    /** 稳态步幅 */
    Cycle,
    /** 制动收脚 */
    Stop,
    /** 举放枪或站蹲切换 */
    Stance,
    /** 站定换脚 */
    TurnInPlace,
    /** 主动蹬地 */
    JumpStart,
    /** 离地 */
    FallLoop,
    /** 接地缓冲 */
    Land
};

/** 蓝图在一次线程安全更新中读取上一帧并提交本帧结果 实例基类不保存该值 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBMotionFrame
{
    GENERATED_BODY()

    /** 动作类别 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    EBBBMotionPhase Phase = EBBBMotionPhase::Idle;

    /** 选中的序列 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    TObjectPtr<UAnimSequence> Clip = nullptr;

    /** 已选序列上的秒数 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float Time = 0.0f;

    /** 播放倍率 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float Rate = 1.0f;

    /** 混合堆栈切换片段的起点 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float EntryTime = 0.0f;

    /** 起跳至承重结束区间 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    bool bAir = false;

    /** 起跳后改变抵肩状态时同组的上身序列 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    TObjectPtr<UAnimSequence> AirUpper = nullptr;

    /** 另一枪姿对齐离地和承重点后的采样秒数 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float AirUpperTime = 0.0f;

    /** 只在空中临时改变枪姿时覆盖上身 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float AirUpperWeight = 0.0f;

    /** 保留原起跳组的足部曲线 单独传递混合后的握枪状态 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float AirCarry = 0.0f;

    /** 地面可接管 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    bool bGround = true;

    /** 支撑方向 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float FootYaw = 0.0f;

    /** 抵消网格方向后的根骨角度 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float RootYaw = 0.0f;

    /** 运动方向残差 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float WarpYaw = 0.0f;

    /** 步幅比例 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float StrideScale = 1.0f;

    /** 是否允许方向校正 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    bool bWarp = false;

    /** 左右脚地面修正的总参与度 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float FootAlpha = 0.0f;

    /** 上身相对脚下的水平角 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float ViewYaw = 0.0f;

    /** 视线俯仰 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float ViewPitch = 0.0f;

    /** 观察或举枪偏移权重 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float ViewAlpha = 0.0f;

    /** 当前视线网格 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    TObjectPtr<UAimOffsetBlendSpace> View = nullptr;

    /** 武器操作期间保留全身轨道的比例 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float BodyWeight = 0.0f;

    /** 抵肩跟踪目标的比例 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float AimWeight = 0.0f;

    /** 最后一次落地速度 */
    UPROPERTY(BlueprintReadOnly, Transient, Category = "Motion")
    float LandingSpeed = 0.0f;

    /** 前一帧目标朝向 */
    UPROPERTY(Transient)
    float Heading = 0.0f;

    /** 以双脚为基准的累计目标角差 */
    UPROPERTY(Transient)
    float PendingYaw = 0.0f;

    /** 起步朝向 */
    UPROPERTY(Transient)
    float EntryAngle = 0.0f;

    /** 直起原片方向 */
    UPROPERTY(Transient)
    float AuthoredAngle = 0.0f;

    /** 转动角速度 */
    UPROPERTY(Transient)
    float YawRate = 0.0f;

    /** 连续同向扫视时长 */
    UPROPERTY(Transient)
    float SweepSeconds = 0.0f;

    /** 等待迈步时长 */
    UPROPERTY(Transient)
    float WaitSeconds = 0.0f;

    /** 持续转弯的有符号时长 */
    UPROPERTY(Transient)
    float CurveSeconds = 0.0f;

    /** 轨迹世界朝向 */
    UPROPERTY(Transient)
    float Course = 0.0f;

    /** 所选片段的标定转角 */
    UPROPERTY(Transient)
    float TurnAmount = 0.0f;

    /** 收脚完成时刻 */
    UPROPERTY(Transient)
    float TurnEnd = 0.0f;

    /** 转角修正倍率 */
    UPROPERTY(Transient)
    float TurnScale = 1.0f;

    /** 片段已消费的累计角 */
    UPROPERTY(Transient)
    float TurnDelta = 0.0f;

    /** 无操作时长 */
    UPROPERTY(Transient)
    float RestSeconds = 0.0f;

    /** 持续离地时长 */
    UPROPERTY(Transient)
    float AirSeconds = 0.0f;

    /** 最后接地速度 */
    UPROPERTY(Transient)
    float PreviousSpeed = 0.0f;

    /** 最后接地移动方向 */
    UPROPERTY(Transient)
    float LastAngle = 0.0f;

    /** 本次离地动作组 */
    UPROPERTY(Transient)
    int32 JumpIndex = INDEX_NONE;

    /** 与本组脚位方向一致的另一枪姿 */
    UPROPERTY(Transient)
    int32 PairedJump = INDEX_NONE;

    /** 下一次待机小动作序号 */
    UPROPERTY(Transient)
    int32 IdleIndex = 0;

    /** 进入当前片段时的抵肩状态 */
    UPROPERTY(Transient)
    bool bReady = false;

    /** 进入当前片段时的蹲伏状态 */
    UPROPERTY(Transient)
    bool bLow = false;

    /** 接地移动档位 */
    UPROPERTY(Transient)
    bool bJog = false;

    /** 尚未真实接地 */
    UPROPERTY(Transient)
    bool bLeftGround = false;

    /** 生命或物理接管中 */
    UPROPERTY(Transient)
    bool bBlocked = false;

    /** 已有可用上一帧 */
    UPROPERTY(Transient)
    bool bInitialized = false;
};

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

    /**
     * @param Previous	本蓝图上一帧的姿势选择
     * @param DeltaTime	本次更新间隔
     * @return 从本帧快照与上次已求值曲线得到的新选择
     */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    FBBBMotionFrame SampleMotion(const FBBBMotionFrame &Previous, float DeltaTime) const;

    /**
     * @param Frame	本帧姿势
     * @param Phase	目标动作
     * @return 是否已选定目标动作
     */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool WantsMotion(const FBBBMotionFrame &Frame, EBBBMotionPhase Phase) const
    {
        return Frame.Phase == Phase;
    }

    /** @return 状态机公开的当前地面状态 */
    FName GetCurrentGroundedStateName() const;

    /** @return 组件空间中的水平移动方向 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    FVector GetStrideDirection() const;

    /** @return 当前允许真实枪口对准目标 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    bool IsWeaponReady() const;

    /** @return 玩法确定的抵肩请求 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    bool IsCombatAimPose() const
    {
        return GetBBBMainAnimInstanceThreadSafe()->Ground.bShouldered;
    }

    /** @return 由原片携枪角度控制的右腕局部增量 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    FRotator GetCarryRotation() const;

    /** @return 运动集需要的额外武器姿势网格 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    UAimOffsetBlendSpace *GetWeaponOffsetGrid() const;

    /** @return 只在运动集使用额外姿势网格时求值 */
    UFUNCTION(BlueprintPure, Category = "Equipment", meta = (BlueprintThreadSafe))
    float GetWeaponGridWeight() const
    {
        return GetWeaponOffsetGrid() ? 1.0f : 0.0f;
    }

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

/** @return 角色动画层是否处于站立步行档位 受实际速度上限降档约束 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsWalking() const
    {
        const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
        return !Main->bSourceCrouching && !IsRunning();
    }

    /** @return 角色是否处于站立奔跑档位 */
    UFUNCTION(BlueprintPure, Category = "Locomotion", meta = (BlueprintThreadSafe))
    bool IsRunning() const
    {
        const auto *Main = GetBBBMainAnimInstanceThreadSafe();
        return Main->bSourceRunning && !Main->bSourceCrouching;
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
    bool RegisterMontageContribution(FName SlotName, UAnimMontage *Montage, float Entry = 0.0f);

    /** 清除全部固定槽位蒙太奇贡献 */
    void ClearMontageContributions();

    /** 清除已经结束播放的固定槽位蒙太奇贡献 */
    void UpdateMontageContributions();

    UPROPERTY(Transient)
    bool bSourceRunning = false;

    /** 地面运动事实由动画系统一次发布 */
    FBBBGroundMotion Ground;

    void SampleAir(FBBBMotionFrame &Frame, float DeltaTime) const;
    void SampleGround(FBBBMotionFrame &Frame, float DeltaTime) const;
    void SampleHeading(FBBBMotionFrame &Frame, float DeltaTime) const;
    void SampleControls(FBBBMotionFrame &Frame, float DeltaTime) const;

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
