#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BBBWork/UBBBNexus/Player/Camera/Input/BBBPlayerCameraInput.h"
#include "BBBWork/UBBBNexus/Player/Camera/Config/BBBPlayerCameraRecoilSettings.h"
#include "BBBPlayerCameraSystem.generated.h"
class ABBBCharacter;
class APlayerController;
class UCameraComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USpringArmComponent;
class UBBBAnimInstance;
class UAnimInstance;

/** 独立玩家相机只持有角色弱引用 */
UCLASS(Blueprintable)
class ABBB_EVAC_API ABBBPlayerCameraSystem : public AActor
{
    GENERATED_BODY()

public:
    ABBBPlayerCameraSystem();
    /**
     * 玩家为观察目标链接唯一输出
     * @param Player        本地控制器
     * @param Target        观察角色
     * @param OutputClass   玩家相机类型
     * @return 链接的相机 创建失败时为空
     */
    static ABBBPlayerCameraSystem *Link(APlayerController &Player, ABBBCharacter &Target,
        TSubclassOf<ABBBPlayerCameraSystem> OutputClass);
    /** @return 无 解除链接时只归还仍由当前相机占用的视角 */
    void Unlink();
    /** @param EndPlayReason 结束原因 @return 无 释放相机专属轮廓材质 */
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    /**
     * 绑定观察目标
     * @param InCharacter	观察角色
     * @param InController	本地控制器
     * @return 无
     */
    void Initialize(ABBBCharacter &InCharacter, APlayerController &InController);
    /**
     * @param Origin		本帧准星起点
     * @param Direction	本帧准星单位方向
     * @param HitWorld	本次准星查询的目标
     * @return 本帧交给角色姿势的世界目标
     */
    FVector UpdateAimDepth(const FVector &Origin, const FVector &Direction, const FVector &HitWorld);
    /** @return 无 丢弃上次视角的深度历史 */
    void ResetAimDepth();
    /**
     * 按本帧控制朝向预测相机世界位置 避免输入阶段读取上一帧臂端位置导致瞄准射线滞后一帧
     * @param Facing	本帧控制朝向
     * @return 预测的本帧相机世界位置
     */
    FVector ResolvePredictedViewLocation(const FRotator &Facing) const;
    /**
     * 提交相机贡献
     * @param Packet	相机输入
     * @return 无
     */
    void Submit(const FBBBPlayerCameraInput &Packet);

    /**
     * 从蓝图指定的动画快照读取本地镜头贡献
     * @param CharacterAnimation	被观察角色的动画实例
     * @param Source			贡献来源 用于隔离不同装备的序号
     * @param FireSequence		已经成立的开火序号
     * @param Settings			当前姿态下的相机配置
     * @return 是否存在有效贡献来源
     */
    UFUNCTION(BlueprintImplementableEvent, Category = "BBB|相机|冲量")
    bool ReadRecoilSource(UBBBAnimInstance *CharacterAnimation, UAnimInstance *&Source,
        int32 &FireSequence, FBBBPlayerCameraRecoilSettings &Settings);

private:
    friend class FBBBCharacterCameraSystem;
    friend class FBBBCharacterViewProcessor;
    friend class FBBBThirdPersonProcessor;
    friend class FBBBFirstPersonProcessor;
    friend class FBBBViewHeightProcessor;
    friend class FBBBCharacterCameraImpulseProcessor;

    /** 纯视觉冲击不参与控制方向 */
    FVector VisualImpulse = FVector::ZeroVector;
    /** 第一人称水平视角 */
    UPROPERTY(EditDefaultsOnly, Category = "相机|第一人称", meta = (ClampMin = "80", ClampMax = "110", DisplayName = "水平视角", ToolTip = "第一人称水平视角 单位度"))
    float EyeFieldOfView = 95.0f;


    /** 近景深度跳变需持续的时间 单位秒 */
    UPROPERTY(EditDefaultsOnly, Category = "相机|瞄准", meta = (ClampMin = "0.0", DisplayName = "深度确认时间"))
    float DepthConfirmSeconds = 0.035f;
    /** 确认后将角色姿势过渡到新深度的时间 单位秒 */
    UPROPERTY(EditDefaultsOnly, Category = "相机|瞄准", meta = (ClampMin = "0.0", DisplayName = "深度过渡时间"))
    float DepthBlendSeconds = 0.040f;

    /** 本地视角采样的射线深度 单位厘米 */
    struct FAimDepthHistory
    {
        double PreviousHitDepth = 0.0;
        double AcceptedDepth = 0.0;
        double PoseDepth = 0.0;
        double BlendStartDepth = 0.0;
        TOptional<double> CandidateSince;
        TOptional<double> BlendSince;
    };
    TOptional<FAimDepthHistory> AimDepthHistory;

    /** 仅本地玩家视图使用的可见内侧轮廓材质 */
    UPROPERTY(EditDefaultsOnly, Category = "相机|角色可读性", meta = (DisplayName = "角色内侧轮廓材质"))
    TSoftObjectPtr<UMaterialInterface> InnerOutlineMaterial;
    /** 相机独占的轮廓参数 不写入共享材质 */
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> InnerOutlineInstance;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BBB|相机", meta = (AllowPrivateAccess = "true", DisplayName = "相机臂"))
    TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BBB|相机", meta = (AllowPrivateAccess = "true", DisplayName = "相机"))
    TObjectPtr<UCameraComponent> Camera;
    /** 常态相机臂长度 单位厘米 */
    UPROPERTY(EditDefaultsOnly, Category = "BBB|相机|构图", meta = (ClampMin = "1.0", DisplayName = "常态相机臂长度"))
    float HipArmLength = 365.0f;
    /** 瞄准相机臂长度 单位厘米 */
    UPROPERTY(EditDefaultsOnly, Category = "BBB|相机|构图", meta = (ClampMin = "1.0", DisplayName = "瞄准相机臂长度"))
    float AimArmLength = 155.0f;
    /** 常态镜头水平视角 单位度 */
    UPROPERTY(EditDefaultsOnly, Category = "BBB|相机|构图", meta = (ClampMin = "30.0", ClampMax = "120.0", DisplayName = "常态水平视角"))
    float HipFieldOfView = 78.0f;
    /** 瞄准镜头水平视角 单位度 */
    UPROPERTY(EditDefaultsOnly, Category = "BBB|相机|构图", meta = (ClampMin = "30.0", ClampMax = "120.0", DisplayName = "瞄准水平视角"))
    float AimFieldOfView = 62.0f;
    /** 常态镜头向右偏移 单位厘米 */
    UPROPERTY(EditDefaultsOnly, Category = "BBB|相机|构图", meta = (ClampMin = "0.0", DisplayName = "常态肩位偏移"))
    float HipShoulderOffset = 48.0f;
    /** 瞄准镜头向右偏移 单位厘米 */
    UPROPERTY(EditDefaultsOnly, Category = "BBB|相机|构图", meta = (ClampMin = "0.0", DisplayName = "瞄准肩位偏移"))
    float AimShoulderOffset = 60.0f;
    /** 常态镜头枢轴相对胶囊中心的高度 单位厘米 */
    UPROPERTY(EditDefaultsOnly, Category = "相机|构图", meta = (DisplayName = "常态枢轴高度"))
    float HipPivotHeight = 91.0f;
    /** 站立瞄准的镜头枢轴相对胶囊中心的高度 单位厘米 */
    UPROPERTY(EditDefaultsOnly, Category = "相机|构图", meta = (DisplayName = "瞄准枢轴高度"))
    float AimPivotHeight = 58.0f;
    /** 蹲伏瞄准在胶囊中心随姿态下降后额外降低的枢轴高度 单位厘米 */
    UPROPERTY(EditDefaultsOnly, Category = "相机|构图", meta = (ClampMin = "0.0", DisplayName = "蹲伏瞄准额外降幅"))
    float AimCrouchPivotDrop = 20.0f;
    /** 举枪或收枪时相机构图完整过渡的时间 单位秒 */
    UPROPERTY(EditDefaultsOnly, Category = "相机|构图", meta = (ClampMin = "0.01", DisplayName = "举枪收枪过渡时间"))
    float AimBlendDuration = 0.20f;
    /** 瞄准时从镜头量起的景深对焦距离 单位厘米 */
    UPROPERTY(EditDefaultsOnly, Category = "相机|景深", meta = (ClampMin = "100.0", DisplayName = "瞄准对焦距离"))
    float AimFocusDistance = 1800.0f;
    /** 瞄准景深的光圈值 数值越大近景模糊越弱 */
    UPROPERTY(EditDefaultsOnly, Category = "相机|景深", meta = (ClampMin = "1.0", ClampMax = "32.0", DisplayName = "瞄准景深光圈"))
    float AimDepthOfFieldFStop = 2.8f;
    /** 胶囊高度变化的镜头过渡时间 单位秒 */
    UPROPERTY(EditDefaultsOnly, Category = "BBB|相机|构图", meta = (ClampMin = "0.01", DisplayName = "站蹲高度过渡时间"))
    float StanceHeightBlendDuration = 0.2f;
    /** 瞄准过渡的线性进度 取值从零到一 */
    float AimBlendProgress = 0.0f;
    /** 当前平滑后的胶囊参考高度 */
    float SmoothedCapsuleHalfHeight = 0.0f;
    /** 本次高度过渡起点 */
    float CapsuleHeightBlendStart = 0.0f;
    /** 实际胶囊提供的高度目标 */
    float CapsuleHeightBlendTarget = 0.0f;
    /** 当前高度过渡已经经过的时间 */
    float CapsuleHeightBlendElapsed = 0.0f;
    TWeakObjectPtr<ABBBCharacter> Character;
    TWeakObjectPtr<APlayerController> Controller;
    /** 当前等待消费的累计相机冲击 */
    TOptional<FBBBPlayerCameraInput> Pending;

    /** 当前相机三轴冲击偏移 */
    FVector RecoilOffset = FVector::ZeroVector;

    /** 未读取到武器贡献时采用的相机基础参数 */
    UPROPERTY(EditDefaultsOnly, Category = "BBB|相机|冲量", meta = (DisplayName = "默认相机后坐力", ToolTip = "无外部配置时使用的镜头冲击与恢复设置"))
    FBBBPlayerCameraRecoilSettings DefaultRecoilSettings;

    /** 最近有效贡献使用的恢复参数 */
    UPROPERTY(Transient)
    FBBBPlayerCameraRecoilSettings ActiveRecoilSettings;

    /** 当前镜头贡献来源 */
    TWeakObjectPtr<UAnimInstance> RecoilSource;

    /** 已经消费的来源开火序号 */
    UPROPERTY(Transient)
    int32 LastFireSequence = 0;

    /** 已消费的角色相机贡献序号 */
    UPROPERTY(Transient)
    uint64 LastCameraRevision = 0;
};
