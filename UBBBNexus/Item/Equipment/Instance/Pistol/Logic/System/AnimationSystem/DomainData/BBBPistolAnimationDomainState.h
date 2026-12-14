#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/AnimationSystem/DomainData/States/BBBPistolAnimationState.h"

/** 记录动画实例已经接收的结果 避免每帧重新播放 */
struct FBBBPistolAnimationDomainState final
{
    /** @return 上次更新动画时记录的状态 */
    const FBBBPistolAnimationState &ReadPistolAnimationState() const
    {
        return AnimationState;
    }

private:
    friend class FBBBPistolPoseProcessor;
    friend class FBBBPistolAnimationProcessor;
    /** 上一次更新动画的记录 */
    FBBBPistolAnimationState AnimationState;
};
