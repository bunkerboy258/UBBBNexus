#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/DomainData/States/BBBRifleAnimationState.h"

/** 持有姿势与上次已表现的动作记录. 动画处理器用它区分持续状态和新事件. */
struct FBBBRifleAnimationDomainState final
{
    /** @return 上次更新动画时记录的状态 */
    const FBBBRifleAnimationState &ReadRifleAnimationState() const
    {
        return AnimationState;
    }

private:
    friend class FBBBRiflePoseProcessor;
    friend class FBBBRiflePresentationProcessor;
    friend class FBBBRifleReloadAnimationProcessor;
    /** 上一次更新动画的记录 */
    FBBBRifleAnimationState AnimationState;
};
