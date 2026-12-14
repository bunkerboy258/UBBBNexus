#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/AnimationSystem/DomainData/States/BBBSMGAnimationState.h"

/** 记录动画实例已经接收的结果 避免每帧重新播放 */
struct FBBBSMGAnimationDomainState final
{
    /** @return 上次更新动画时记录的状态 */
    const FBBBSMGAnimationState &ReadSMGAnimationState() const
    {
        return AnimationState;
    }

private:
    friend class FBBBSMGPoseProcessor;
    friend class FBBBSMGAnimationProcessor;
    /** 上一次更新动画的记录 */
    FBBBSMGAnimationState AnimationState;
};
