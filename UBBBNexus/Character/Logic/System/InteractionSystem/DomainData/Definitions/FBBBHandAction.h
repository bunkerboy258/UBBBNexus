#pragma once

#include "CoreMinimal.h"
#include "FBBBHandAction.generated.h"

/** 本轮装备收取的事实 固定起始姿势和交接阶段 */
USTRUCT()
struct FBBBHandAction final
{
    GENERATED_BODY()

    /** 本角色收取阶段的递增版本 */
    UPROPERTY()
    uint64 Revision = 0;

    /** 同一动作的开始 交接与结束使用同一编号 */
    UPROPERTY()
    uint64 Serial = 0;

    /** 按服务器时钟表示的开始时刻 */
    UPROPERTY()
    double StartTime = 0.0;

    /** 从背后取出 */
    UPROPERTY()
    bool bDrawing = false;

    /** 把当前装备背回 */
    UPROPERTY()
    bool bStowing = false;

    /** 已完成手和背之间的交接 */
    UPROPERTY()
    bool bTransferred = false;

    /** 动作开始时处于蹲姿 */
    UPROPERTY()
    bool bCrouched = false;

    /** 动作开始时的抵肩姿势 */
    UPROPERTY()
    bool bShouldered = false;

    /** @return 是否仍占用双手 */
    bool IsActive() const
    {
        return bDrawing || bStowing;
    }

    /** @return 当前是否挂在背部 */
    bool IsOnBack() const
    {
        return (bDrawing && !bTransferred) || (bStowing && bTransferred);
    }
};
