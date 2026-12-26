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

/** 四向动画槽位集合 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBLocomotionCardinal4
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> Forward = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> Backward = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> Left = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "动画")
    TObjectPtr<UAnimSequence> Right = nullptr;

    /** @return 按四向枚举返回对应序列 缺失时回退至前向 */
    UAnimSequence *Select(EBBBLocomotionDirection4 Direction) const;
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

    /** 站立原地转身 90/180 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "原地转身")
    TObjectPtr<UAnimSequence> Turn90Left = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "原地转身")
    TObjectPtr<UAnimSequence> Turn90Right = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "原地转身")
    TObjectPtr<UAnimSequence> Turn180Left = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "原地转身")
    TObjectPtr<UAnimSequence> Turn180Right = nullptr;

    /** 瞄准原地转身 90/180 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "原地转身")
    TObjectPtr<UAnimSequence> AimTurn90Left = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "原地转身")
    TObjectPtr<UAnimSequence> AimTurn90Right = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "原地转身")
    TObjectPtr<UAnimSequence> AimTurn180Left = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "原地转身")
    TObjectPtr<UAnimSequence> AimTurn180Right = nullptr;

    /** 八向步行循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    FBBBLocomotionDirectional8 WalkCycles;

    /** 八向跑步循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    FBBBLocomotionDirectional8 JogCycles;

    /** 八向瞄准步行循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    FBBBLocomotionDirectional8 AimWalkCycles;

    /** 四向蹲走循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    FBBBLocomotionCardinal4 CrouchCycles;

    /** 冲刺前向循环 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "循环移动")
    TObjectPtr<UAnimSequence> SprintCycle = nullptr;

    /** 四向起跑片段 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionCardinal4 WalkStarts;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionCardinal4 JogStarts;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionCardinal4 AimWalkStarts;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionCardinal4 CrouchStarts;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    TObjectPtr<UAnimSequence> SprintStart = nullptr;

    /** 四向停步片段 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionCardinal4 WalkStops;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionCardinal4 JogStops;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionCardinal4 AimWalkStops;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    FBBBLocomotionCardinal4 CrouchStops;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "启停")
    TObjectPtr<UAnimSequence> SprintStop = nullptr;

    /** 四向折返急停（Forward=后转前, Backward=前转后, Left=右转左, Right=左转右） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "折返")
    FBBBLocomotionCardinal4 WalkPivots;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "折返")
    FBBBLocomotionCardinal4 JogPivots;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "折返")
    FBBBLocomotionCardinal4 AimWalkPivots;

    /** 空中三段 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中")
    TObjectPtr<UAnimSequence> JumpStart = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中")
    TObjectPtr<UAnimSequence> FallLoop = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中")
    TObjectPtr<UAnimSequence> JumpLand = nullptr;

    /** 9 向瞄准偏移混合空间（空手可留空） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "瞄准偏移")
    TObjectPtr<UAimOffsetBlendSpace> AimOffset = nullptr;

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
