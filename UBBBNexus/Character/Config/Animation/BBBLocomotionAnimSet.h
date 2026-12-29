#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BBBLocomotionAnimSet.generated.h"

class UAimOffsetBlendSpace;
class UAnimSequence;

/** 四向离散运动方向 */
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

/** 八向动画槽位集合 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBLocomotionDirectional8
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> Forward = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> ForwardLeft = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> ForwardRight = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> Left = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> Right = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> BackwardLeft = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> BackwardRight = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> Backward = nullptr;

    /** @return 是否配置了独立斜向动画（用于区分 8 向实拍与 4 向循环） */
    bool HasDiagonals() const;

    /** @return 按八向枚举返回对应序列 缺失时回退至邻近四向或前向 */
    UAnimSequence *Select(EBBBLocomotionDirection8 Direction) const;
};

/**
 * 单个动画层使用的纯状态机运动资产集
 * Base 层驱动唯一状态机，各子层（Unarmed / Rifle / Pistol / Shotgun）仅替换本资产即可。
 */
UCLASS(BlueprintType)
class ABBB_EVAC_API UBBBLocomotionAnimSet final : public UDataAsset
{
    GENERATED_BODY()

public:
    /** 站立待机循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "待机")
    TObjectPtr<UAnimSequence> StandIdle = nullptr;

    /** 瞄准待机循环（空手可留空回退至 StandIdle） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "待机")
    TObjectPtr<UAnimSequence> AimIdle = nullptr;

    /** 蹲伏待机循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "待机")
    TObjectPtr<UAnimSequence> CrouchIdle = nullptr;

    /** 蹲伏瞄准待机循环（空则回退至 CrouchIdle） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "待机")
    TObjectPtr<UAnimSequence> CrouchAimIdle = nullptr;

    /** 站立举枪全身过渡 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "待机", meta = (DisplayName = "站立举枪"))
    TObjectPtr<UAnimSequence> StandRaise = nullptr;

    /** 站立收枪全身过渡 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "待机", meta = (DisplayName = "站立收枪"))
    TObjectPtr<UAnimSequence> StandLower = nullptr;

    /** 蹲伏举枪全身过渡 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "待机", meta = (DisplayName = "蹲伏举枪"))
    TObjectPtr<UAnimSequence> CrouchRaise = nullptr;

    /** 蹲伏收枪全身过渡 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "待机", meta = (DisplayName = "蹲伏收枪"))
    TObjectPtr<UAnimSequence> CrouchLower = nullptr;

    /** 八向步行循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    FBBBLocomotionDirectional8 WalkCycles;

    /** 八向跑步循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    FBBBLocomotionDirectional8 JogCycles;

    /** 八向瞄准跑步循环（空则回退至 JogCycles） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    FBBBLocomotionDirectional8 JogAimCycles;

    /** 八向瞄准步行循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    FBBBLocomotionDirectional8 AimWalkCycles;

    /** 八向蹲走循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    FBBBLocomotionDirectional8 CrouchCycles8;

    /** 八向蹲伏瞄准循环（空则回退至 CrouchCycles8） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    FBBBLocomotionDirectional8 CrouchAimCycles8;

    /** 冲刺方向循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    FBBBLocomotionDirectional8 SprintCycles;

    /** 定向起跑片段 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 WalkStarts;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 JogStarts;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 JogAimStarts;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 AimWalkStarts;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 CrouchStarts;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 CrouchAimStarts;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 SprintStarts;

    /** 定向停步片段（主槽/左脚抬起停步） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 WalkStops;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 WalkStopsRightUp;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 JogStops;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 JogStopsRightUp;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 JogAimStops;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 JogAimStopsRightUp;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 AimWalkStops;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 AimWalkStopsRightUp;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 CrouchStops;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 CrouchStopsRightUp;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 CrouchAimStops;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 CrouchAimStopsRightUp;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 SprintStops;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionDirectional8 SprintStopsRightUp;

    /** 空中三段 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中")
    TObjectPtr<UAnimSequence> JumpStart = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中")
    TObjectPtr<UAnimSequence> FallLoop = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中")
    TObjectPtr<UAnimSequence> JumpLand = nullptr;

    /** 9 向瞄准偏移混合空间（站姿，空手可留空） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "瞄准偏移")
    TObjectPtr<UAimOffsetBlendSpace> AimOffset = nullptr;

    /** 9 向瞄准偏移混合空间（蹲姿，空则回退至 AimOffset） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "瞄准偏移")
    TObjectPtr<UAimOffsetBlendSpace> CrouchAimOffset = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "急转", meta = (DisplayName = "步行左脚急转", ToolTip = "按离开急转点的方向选择片段"))
    FBBBLocomotionDirectional8 WalkPivots;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "急转", meta = (DisplayName = "步行右脚急转", ToolTip = "按离开急转点的方向选择片段"))
    FBBBLocomotionDirectional8 WalkPivotsRight;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "急转", meta = (DisplayName = "跑步左脚急转", ToolTip = "按离开急转点的方向选择片段"))
    FBBBLocomotionDirectional8 JogPivots;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "急转", meta = (DisplayName = "跑步右脚急转", ToolTip = "按离开急转点的方向选择片段"))
    FBBBLocomotionDirectional8 JogPivotsRight;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "急转", meta = (DisplayName = "蹲走左脚急转", ToolTip = "按离开急转点的方向选择片段"))
    FBBBLocomotionDirectional8 CrouchPivots;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "急转", meta = (DisplayName = "蹲走右脚急转", ToolTip = "按离开急转点的方向选择片段"))
    FBBBLocomotionDirectional8 CrouchPivotsRight;

    /** 滑铲进出与循环（纯状态机驱动，零 PoseSearch） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "滑铲")
    TObjectPtr<UAnimSequence> SlideEntryLeft = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "滑铲")
    TObjectPtr<UAnimSequence> SlideEntryRight = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "滑铲")
    TObjectPtr<UAnimSequence> SlideLoop = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "滑铲")
    TObjectPtr<UAnimSequence> SlideExitStandIdle = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "滑铲")
    TObjectPtr<UAnimSequence> SlideExitCrouchIdle = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "滑铲")
    TObjectPtr<UAnimSequence> SlideExitWalk = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "滑铲")
    TObjectPtr<UAnimSequence> SlideExitRun = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "滑铲")
    TObjectPtr<UAnimSequence> SlideExitCrouchWalk = nullptr;

    /** 各步态循环动画基准速度（用于步速匹配与步幅缩放） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "速度基准")
    float WalkRefSpeed = 165.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "速度基准")
    float AimWalkRefSpeed = 165.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "速度基准")
    float CrouchRefSpeed = 150.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "速度基准")
    float JogRefSpeed = 375.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "速度基准")
    float SprintRefSpeed = 600.0f;

    /** @return 八向枚举对应的制作基准角（度，左负右正） */
    static float GetAuthoredAngle8(EBBBLocomotionDirection8 Direction);

    /** @return 四向枚举对应的制作基准角（度，左负右正） */
    static float GetAuthoredAngle4(EBBBLocomotionDirection4 Direction);

    /** @return 带滞回防抖的八向离散方向选择 */
    static EBBBLocomotionDirection8 SelectDirection8(float RelativeAngleDegrees, EBBBLocomotionDirection8 Previous, float HysteresisDegrees = 8.0f);

    /** @return 带滞回防抖的四向离散方向选择 */
    static EBBBLocomotionDirection4 SelectDirection4(float RelativeAngleDegrees, EBBBLocomotionDirection4 Previous, float HysteresisDegrees = 10.0f);
};
