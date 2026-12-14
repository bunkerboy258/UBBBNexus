#pragma once

#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

#include "CoreMinimal.h"

struct FBBBCharacterInputContext;

/**
 * 记录这次瞄准输入和目标点 角色能否进入瞄准由 AimStateProcessor 检查
 * 本帧未提交时黑板保留上帧值
 */
struct FBBBCharacterAimLocalControlPacket final
{

    FVector AimTargetWorld = FVector::ZeroVector;

    bool bAim = false;

    /** 动画使用的姿势目标 */
    TOptional<FVector> PoseAimTargetWorld;

    /**
     * 保留本轮最后一次提交的值
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterAimLocalControlPacket &Other)
    {
        *this = Other;
    }

    /** @return 包内容是否合法 */
    bool IsValid() const
    {
        return !AimTargetWorld.ContainsNaN() && (!PoseAimTargetWorld.IsSet() || !PoseAimTargetWorld->ContainsNaN());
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
        Context.Control.PoseAimTargetWorld = PoseAimTargetWorld.Get(AimTargetWorld);
    }
};
