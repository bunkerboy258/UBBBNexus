#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/AnimationSystem/DomainData/States/BBBShotgunAnimationState.h"

/** 记录动画实例已经接收的结果 避免每帧重新播放 */
struct FBBBShotgunAnimationDomainState final
{
    /** @return 上次更新动画时记录的状态 */
    const FBBBShotgunAnimationState &ReadShotgunAnimationState() const
    {
        return AnimationState;
    }

private:
    friend class FBBBShotgunPoseProcessor;
    friend class FBBBShotgunAnimationProcessor;
    /** 上一次更新动画的记录 */
    FBBBShotgunAnimationState AnimationState;
};
