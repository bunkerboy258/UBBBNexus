#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/AnimationSystem/DomainData/States/BBBLMGAnimationState.h"

/** 记录动画实例已经接收的结果 避免每帧重新播放 */
struct FBBBLMGAnimationDomainState final
{
    /** @return 上次更新动画时记录的状态 */
    const FBBBLMGAnimationState &ReadLMGAnimationState() const
    {
        return AnimationState;
    }

private:
    friend class FBBBLMGPoseProcessor;
    friend class FBBBLMGAnimationProcessor;
    /** 上一次更新动画的记录 */
    FBBBLMGAnimationState AnimationState;
};
