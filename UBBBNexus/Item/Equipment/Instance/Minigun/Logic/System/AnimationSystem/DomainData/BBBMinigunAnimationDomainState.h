#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/AnimationSystem/DomainData/States/BBBMinigunAnimationState.h"

/** 记录动画实例已经接收的结果 避免每帧重新播放 */
struct FBBBMinigunAnimationDomainState final
{
    /** @return 上次更新动画时记录的状态 */
    const FBBBMinigunAnimationState &ReadMinigunAnimationState() const
    {
        return AnimationState;
    }

private:
    friend class FBBBMinigunPoseProcessor;
    friend class FBBBMinigunAnimationProcessor;
    /** 上一次更新动画的记录 */
    FBBBMinigunAnimationState AnimationState;
};
