#pragma once

#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

#include "CoreMinimal.h"

struct FBBBCharacterInputContext;

/**
 * 瞄准基底快照包 每帧覆盖控制基座的瞄准意图
 * 本帧未提交时黑板保留上帧值
 */
struct FBBBCharacterAimLocalControlPacket final
{

    FVector AimTargetWorld = FVector::ZeroVector;

    bool bAim = false;

    /** 本帧准星射线的世界起点 */
    FVector AimRayOrigin = FVector::ZeroVector;

    /** 本帧准星射线的单位方向 只提供目标点的输入使用零向量 */
    FVector AimRayDirection = FVector::ZeroVector;

    /** @return 包内容是否合法 */
    bool IsValid() const
    {
        return !AimTargetWorld.ContainsNaN() && !AimRayOrigin.ContainsNaN() && !AimRayDirection.ContainsNaN();
    }

    /**
     * 检查本帧是否允许执行
     * @param Context	黑板上下文
     * @return 是否允许执行
     */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return (Context.Life.bActionsAllowed && !Context.RescueInputs.bBegin) || !bAim;
    }

    /**
     * 覆盖控制基座的瞄准意图
     * @param Context	黑板上下文
     */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.Control.AimTargetWorld = AimTargetWorld;
        Context.Control.bAim = bAim;
        Context.Control.AimRayOrigin = AimRayOrigin;
        Context.Control.AimRayDirection = AimRayDirection;
    }
};
