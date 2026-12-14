#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/AnimationSystem/DomainData/States/BBBSniperAnimationState.h"

/** 记录动画实例已经接收的结果 避免每帧重新播放 */
struct FBBBSniperAnimationDomainState final
{
    /** @return 上次更新动画时记录的状态 */
    const FBBBSniperAnimationState &ReadSniperAnimationState() const
    {
        return AnimationState;
    }

private:
    friend class FBBBSniperPoseProcessor;
    friend class FBBBSniperAnimationProcessor;
    /** 上一次更新动画的记录 */
    FBBBSniperAnimationState AnimationState;
};
