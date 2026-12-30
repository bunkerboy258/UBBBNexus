#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BBBLocomotionAnimSet.generated.h"

class UAnimMontage;
class UAimOffsetBlendSpace;
class UAnimSequence;

/** 起步与制动的主要方向 */
UENUM(BlueprintType)
enum class EBBBLocomotionDirection4 : uint8
{
    Forward,
    Backward,
    Left,
    Right
};

/** 八向离散运动方向 */
UENUM(BlueprintType)
enum class EBBBLocomotionDirection8 : uint8
{
    Forward,
    ForwardLeft,
    ForwardRight,
    Left,
    Right,
    BackwardLeft,
    BackwardRight,
    Backward
};

/** 实际移动方向与成组的起步 循环和收步 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBStrideDirection
{
    GENERATED_BODY()

    /** 移动方向 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "移动方向", ToolTip = "移动方向"))
    EBBBLocomotionDirection8 Direction = EBBBLocomotionDirection8::Forward;

    /** 循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "循环", ToolTip = "循环"))
    TObjectPtr<UAnimSequence> Cycle = nullptr;

    /** 根轨迹实速(cm/s) */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "根轨迹实速(cm/s)", ToolTip = "根轨迹实速(cm/s)"))
    float Speed = 0.0f;

    /** 从后退接入的侧移 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "从后退接入的侧移", ToolTip = "从后退接入的侧移"))
    TObjectPtr<UAnimSequence> Backpedal = nullptr;

    /** 后撤侧移实速(cm/s) */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "后撤侧移实速(cm/s)", ToolTip = "后撤侧移实速(cm/s)"))
    float BackpedalSpeed = 0.0f;

    /** 起步 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "起步", ToolTip = "起步"))
    TObjectPtr<UAnimSequence> Start = nullptr;

    /** 另一脚起步 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "另一脚起步", ToolTip = "另一脚起步"))
    TObjectPtr<UAnimSequence> SecondStart = nullptr;

    /** 收步 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "收步", ToolTip = "收步"))
    TObjectPtr<UAnimSequence> Stop = nullptr;

    /** 另一脚收步 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "另一脚收步", ToolTip = "另一脚收步"))
    TObjectPtr<UAnimSequence> SecondStop = nullptr;
};

/** 单次站定换脚 连续换脚或转身后向前迈步 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBTurnStep
{
    GENERATED_BODY()

    /** 按人体朝向标定 右正左负 单位度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "换脚", meta = (DisplayName = "转角", ToolTip = "按人体朝向标定 右正左负 单位度"))
    float Angle = 0.0f;

    /** 换脚片段 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "换脚", meta = (DisplayName = "换脚片段", ToolTip = "换脚片段"))
    TObjectPtr<UAnimSequence> Clip = nullptr;

    /** 可连续换脚 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "换脚", meta = (DisplayName = "可连续换脚", ToolTip = "可连续换脚"))
    bool bContinuous = false;

    /** 双脚进入收尾姿势的时间 单位秒 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "换脚", meta = (DisplayName = "双脚收稳时间", ToolTip = "双脚进入收尾姿势的时间 单位秒"))
    float SettleTime = 0.0f;
};

/** 同一步态和举枪姿势的步法 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBStrideSet
{
    GENERATED_BODY()

    /** 方向片段 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "方向片段", ToolTip = "方向片段"))
    TArray<FBBBStrideDirection> Directions;

    /** 转向前进起步 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "转向前进起步", ToolTip = "转向前进起步"))
    TArray<FBBBTurnStep> TurningStarts;

    /** 左弧线 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "左弧线", ToolTip = "左弧线"))
    TObjectPtr<UAnimSequence> CurveLeft = nullptr;

    /** 右弧线 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "右弧线", ToolTip = "右弧线"))
    TObjectPtr<UAnimSequence> CurveRight = nullptr;

    /** 圆弧参考速度(cm/s) */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "圆弧参考速度(cm/s)", ToolTip = "圆弧参考速度(cm/s)"))
    float CurveSpeed = 0.0f;

    /** 圆弧参考转速(度/秒) */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "步态", meta = (DisplayName = "圆弧参考转速(度/秒)", ToolTip = "圆弧参考转速(度/秒)"))
    float CurveRate = 0.0f;

    /**
     * @param Direction	已选八向运动方向
     * @return 对应方向数据
     */
    const FBBBStrideDirection *Find(EBBBLocomotionDirection8 Direction) const;
};

/** 同一姿态的休息 过渡和观察 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBBodyPosture
{
    GENERATED_BODY()

    /** 基础待机 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "身体", meta = (DisplayName = "基础待机", ToolTip = "基础待机"))
    TObjectPtr<UAnimSequence> Idle = nullptr;

    /** 交替待机 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "身体", meta = (DisplayName = "交替待机", ToolTip = "交替待机"))
    TObjectPtr<UAnimSequence> Alternate = nullptr;

    /** 长时间待机 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "身体", meta = (DisplayName = "长时间待机", ToolTip = "长时间待机"))
    TArray<TObjectPtr<UAnimSequence>> Fidgets;

    /** 切换举枪姿势 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "身体", meta = (DisplayName = "切换举枪姿势", ToolTip = "切换举枪姿势"))
    TObjectPtr<UAnimSequence> ChangeGrip = nullptr;

    /** 切换站蹲 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "身体", meta = (DisplayName = "切换站蹲", ToolTip = "切换站蹲"))
    TObjectPtr<UAnimSequence> ChangeHeight = nullptr;

    /** 原地换脚 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "身体", meta = (DisplayName = "原地换脚", ToolTip = "原地换脚"))
    TArray<FBBBTurnStep> Turns;

    /** 观察或瞄准偏移 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "身体", meta = (DisplayName = "观察或瞄准偏移", ToolTip = "观察或瞄准偏移"))
    TObjectPtr<UAimOffsetBlendSpace> View = nullptr;

    /** 从背后取枪 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "收取装备", meta = (DisplayName = "从背后取枪", ToolTip = "从背后取枪"))
    TObjectPtr<UAnimMontage> Draw = nullptr;

    /** 将枪背回 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "收取装备", meta = (DisplayName = "将枪背回", ToolTip = "将枪背回"))
    TObjectPtr<UAnimMontage> Stow = nullptr;

    /** 取枪前相对 spine_03 的枪身变换 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "收取装备", meta = (DisplayName = "取枪背负偏移", ToolTip = "取枪交接时相对 spine_03 的枪身变换"))
    FTransform DrawBackGrip = FTransform::Identity;

    /** 收枪后相对 spine_03 的枪身变换 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "收取装备", meta = (DisplayName = "收枪背负偏移", ToolTip = "收枪交接时相对 spine_03 的枪身变换"))
    FTransform StowBackGrip = FTransform::Identity;

};

/** 离地时一次选定整组 直到落地承重 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBJumpPhrase
{
    GENERATED_BODY()

    /** 原地 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "原地", ToolTip = "原地"))
    bool bStationary = false;

    /** 抵肩 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "抵肩", ToolTip = "抵肩"))
    bool bShouldered = false;

    /** 跑跳 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "跑跳", ToolTip = "跑跳"))
    bool bRunning = false;

    /** 起跳时左脚抬起 只在移动跳配对时使用 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "左脚抬起", ToolTip = "在同方向跳跃中匹配另一种枪姿的上身"))
    bool bLeftFootUp = false;

    /** 起跳方向 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "起跳方向", ToolTip = "起跳方向"))
    EBBBLocomotionDirection4 Direction = EBBBLocomotionDirection4::Forward;

    /** 起跳 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "起跳", ToolTip = "起跳"))
    TObjectPtr<UAnimSequence> Takeoff = nullptr;

    /** 空中 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "空中", ToolTip = "空中"))
    TObjectPtr<UAnimSequence> Air = nullptr;

    /** 着地 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "着地", ToolTip = "着地"))
    TObjectPtr<UAnimSequence> Landing = nullptr;

    /** 落地片段开始到第一次脚掌触地的秒数 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "初次接地时间", ToolTip = "落地片段开始到第一次脚掌触地的秒数"))
    float TouchTime = 0.0f;

    /** 允许移动循环接管的最早时刻 单位秒 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "完成承重时间", ToolTip = "允许移动循环接管的最早时刻 单位秒"))
    float LoadTime = 0.0f;
};

/** 原地和移动动作均来自当前姿势集合 胶囊只读取标定后的速度 */
UCLASS(BlueprintType)
class ABBB_EVAC_API UBBBLocomotionAnimSet final : public UDataAsset
{
    GENERATED_BODY()

public:
    /** 站立 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "身体", meta = (DisplayName = "站立", ToolTip = "站立"))
    FBBBBodyPosture Stand;

    /** 站立抵肩 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "身体", meta = (DisplayName = "站立抵肩", ToolTip = "站立抵肩"))
    FBBBBodyPosture Raised;

    /** 蹲姿 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "身体", meta = (DisplayName = "蹲姿", ToolTip = "蹲姿"))
    FBBBBodyPosture Crouched;

    /** 蹲姿抵肩 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "身体", meta = (DisplayName = "蹲姿抵肩", ToolTip = "蹲姿抵肩"))
    FBBBBodyPosture LowRaised;

    /** 步行 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "移动", meta = (DisplayName = "步行", ToolTip = "步行"))
    FBBBStrideSet Walk;

    /** 抵肩步行 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "移动", meta = (DisplayName = "抵肩步行", ToolTip = "抵肩步行"))
    FBBBStrideSet WalkRaised;

    /** 奔跑 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "移动", meta = (DisplayName = "奔跑", ToolTip = "奔跑"))
    FBBBStrideSet Jog;

    /** 抵肩奔跑 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "移动", meta = (DisplayName = "抵肩奔跑", ToolTip = "抵肩奔跑"))
    FBBBStrideSet JogRaised;

    /** 蹲走 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "移动", meta = (DisplayName = "蹲走", ToolTip = "蹲走"))
    FBBBStrideSet LowWalk;

    /** 抵肩蹲走 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "移动", meta = (DisplayName = "抵肩蹲走", ToolTip = "抵肩蹲走"))
    FBBBStrideSet LowWalkRaised;

    /** 跳跃组合 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "跳跃组合", ToolTip = "跳跃组合"))
    TArray<FBBBJumpPhrase> Jumps;

    /** 站姿腰射偏移 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "武器姿势", meta = (DisplayName = "站姿腰射偏移", ToolTip = "站姿腰射偏移"))
    TObjectPtr<UAimOffsetBlendSpace> RecoilHip = nullptr;

    /** 站姿瞄准偏移 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "武器姿势", meta = (DisplayName = "站姿瞄准偏移", ToolTip = "站姿瞄准偏移"))
    TObjectPtr<UAimOffsetBlendSpace> RecoilAim = nullptr;

    /** 蹲姿射击偏移 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "武器姿势", meta = (DisplayName = "蹲姿射击偏移", ToolTip = "蹲姿射击偏移"))
    TObjectPtr<UAimOffsetBlendSpace> RecoilCrouch = nullptr;


    /**
     * @param bLow		是否蹲姿
     * @param bShouldered	是否抵肩
     * @return 对应的身体姿势
     */
    const FBBBBodyPosture &Posture(bool bLow, bool bShouldered) const;

    /**
     * @param bLow		是否蹲姿
     * @param bRun		是否跑步
     * @param bShouldered	是否抵肩
     * @return 当前移动的方向集合
     */
    const FBBBStrideSet &Strides(bool bLow, bool bRun, bool bShouldered) const;

    /**
     * @param Angle		方向角
     * @param Previous	上一帧八向
     * @param Margin		滞回角度
     * @return 带滞回的最近八向
     */
    static EBBBLocomotionDirection8 SelectDirection8(float Angle, EBBBLocomotionDirection8 Previous, float Margin = 5.0f);

    /**
     * @param Direction	循环方向
     * @return 标准角度
     */
    static float GetAuthoredAngle8(EBBBLocomotionDirection8 Direction);

    /**
     * @param Direction	起跳方向
     * @return 标准角度
     */
    static float GetAuthoredAngle4(EBBBLocomotionDirection4 Direction);
};
