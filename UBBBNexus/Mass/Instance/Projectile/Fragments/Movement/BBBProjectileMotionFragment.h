#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"

#include "BBBProjectileMotionFragment.generated.h"

/** 上一步的位置和上次检测的位置要分开记 远处的表现可能隔几帧才做一次检测 */
USTRUCT()
struct ABBB_EVAC_API FBBBProjectileMotionFragment final : public FMassFragment
{
    GENERATED_BODY()

    /** 子弹出生时的枪口位置 */
    FVector SpawnLocation = FVector::ZeroVector;

    /** 当前步进前的位置 */
    FVector PreviousLocation = FVector::ZeroVector;

    /** 上次完成碰撞检测的位置 远端预算弹用此点追赶到当前位置 */
    FVector LastCheckLocation = FVector::ZeroVector;

    /** 是否已经消费出生输入 */
    bool bInitialized = false;

    /** 当前弹丸使用的世界重力倍率 */
    float GravityScale = 0.0f;

    /** 碰撞后停止运动 引信仍继续计时 */
    bool bResting = false;

    /** 在一次移动中走完本次弹程 供同批破片统一结算 */
    bool bCompleteInOneStep = false;
};
