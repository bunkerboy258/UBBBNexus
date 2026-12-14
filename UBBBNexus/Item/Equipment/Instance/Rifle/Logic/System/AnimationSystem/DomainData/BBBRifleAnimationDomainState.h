#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/DomainData/States/BBBRifleAnimationState.h"

/** 记录动画实例已经接收的结果 避免每帧重新播放 */
struct FBBBRifleAnimationDomainState final
{
    /** @return 上次更新动画时记录的状态 */
    const FBBBRifleAnimationState &ReadRifleAnimationState() const
    {
        return AnimationState;
    }

private:
    friend class FBBBRiflePoseProcessor;
    friend class FBBBRifleAnimationProcessor;
    /** 上一次更新动画的记录 */
    FBBBRifleAnimationState AnimationState;
};
