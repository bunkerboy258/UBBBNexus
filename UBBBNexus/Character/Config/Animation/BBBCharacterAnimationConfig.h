#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "BBBCharacterAnimationConfig.generated.h"

class UAnimInstance;
class UAnimMontage;

/** 布娃娃起身四向蒙太奇组（俯卧/仰卧/左侧卧/右侧卧） */
USTRUCT(BlueprintType)
struct FBBBGetUpDirectionalMontages
{
    GENERATED_BODY()

    /** 俯卧（面朝下）起身蒙太奇 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "起身", meta = (DisplayName = "俯卧起身 (F)"))
    TObjectPtr<UAnimMontage> Front = nullptr;

    /** 仰卧（面朝上）起身蒙太奇 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "起身", meta = (DisplayName = "仰卧起身 (B)"))
    TObjectPtr<UAnimMontage> Back = nullptr;

    /** 左侧卧起身蒙太奇 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "起身", meta = (DisplayName = "左侧卧起身 (L)"))
    TObjectPtr<UAnimMontage> Left = nullptr;

    /** 右侧卧起身蒙太奇 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "起身", meta = (DisplayName = "右侧卧起身 (R)"))
    TObjectPtr<UAnimMontage> Right = nullptr;
};

/**
 * 配置动画系统从角色实际运动中识别表现事实所需的阈值
 */
USTRUCT(BlueprintType)
struct FBBBCharacterAnimationConfig
{
    GENERATED_BODY()
    /** 布娃娃静止站立四向起身蒙太奇 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "起身", meta = (DisplayName = "站立起身蒙太奇"))
    FBBBGetUpDirectionalMontages GetUpStand;
    /** 布娃娃蹲伏四向起身蒙太奇 低顶或按住蹲伏时使用 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "起身", meta = (DisplayName = "蹲伏起身蒙太奇"))
    FBBBGetUpDirectionalMontages GetUpCrouch;
    /** 布娃娃步行四向起身蒙太奇 存在移动输入时使用 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "起身", meta = (DisplayName = "步行起身蒙太奇"))
    FBBBGetUpDirectionalMontages GetUpWalk;
    /** 布娃娃奔跑四向起身蒙太奇 存在奔跑移动输入时使用 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "起身", meta = (DisplayName = "奔跑起身蒙太奇"))
    FBBBGetUpDirectionalMontages GetUpRun;
    /** 布娃娃左翻滚起身蒙太奇 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "起身", meta = (DisplayName = "左翻滚起身 (L)"))
    TObjectPtr<UAnimMontage> GetUpRollLeft = nullptr;
    /** 布娃娃右翻滚起身蒙太奇 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "起身", meta = (DisplayName = "右翻滚起身 (R)"))
    TObjectPtr<UAnimMontage> GetUpRollRight = nullptr;
    /** 高处失重坠落期间循环播放的挣扎全身动作 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "起身", meta = (DisplayName = "坠落失重挣扎动作"))
    TArray<TObjectPtr<class UAnimMontage>> FallFlailMontages;
    /** 空手快速近战动作 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "空手快速近战"))
    TObjectPtr<class UAnimMontage> UnarmedQuickMeleeMontage = nullptr;

    /** 倒地等待期间循环播放的全身动作 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "倒地保持动作"))
    TObjectPtr<class UAnimMontage> DownedHoldMontage = nullptr;

    /** 接受救援的全身动作 成功由动作内的逻辑通知提交输入 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "接受救援动作"))
    TObjectPtr<class UAnimMontage> ReceiveRescueMontage = nullptr;

    /** 救援者持续帮扶的全身动作 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "帮扶保持动作"))
    TObjectPtr<class UAnimMontage> HelpRescueMontage = nullptr;

    /** 获救后恢复站立的全身动作 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "站立起身动作"))
    TObjectPtr<class UAnimMontage> RecoverStandMontage = nullptr;

    /** 获救后恢复蹲伏的全身动作 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "蹲伏起身动作"))
    TObjectPtr<class UAnimMontage> RecoverCrouchMontage = nullptr;

    /** 移动或帮扶结束时覆盖全身动作并收势回到运动 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "生命动作退出收势"))
    TObjectPtr<class UAnimMontage> LifeActionReturnMontage = nullptr;

    /** 未装备专用动画层时链接的默认动画层 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|动画|动画层", meta = (DisplayName = "默认动画层类"))
    TSubclassOf<UAnimInstance> DefaultAnimationLayerClass;

    /** 角色实际水平转速超过该值时生成对应方向的原地转身信号 单位为度每秒 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|动画|朝向", meta = (ClampMin = "0.0", DisplayName = "转身信号转速阈值"))
    float TurnSignalRateThreshold = 20.0f;

    /** 将角色离散旋转量转换为稳定动画转速所使用的低通时间 单位为秒 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|动画|朝向", meta = (ClampMin = "0.001", DisplayName = "转速平滑时间"))
    float TurnRateSmoothingTime = 0.12f;

    /** 动画转速每秒允许变化的最大幅度 单位为度每平方秒 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|动画|朝向", meta = (ClampMin = "0.0", DisplayName = "最大转速变化速度"))
    float MaxTurnRateChangeSpeed = 720.0f;

    /** 额外瞄准上下与左右偏移的最大绝对角度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|动画|冲量", meta = (DisplayName = "瞄准冲量角度上限"))
    FVector2D RecoilLimitDegrees = FVector2D(30.0f, 30.0f);

};
