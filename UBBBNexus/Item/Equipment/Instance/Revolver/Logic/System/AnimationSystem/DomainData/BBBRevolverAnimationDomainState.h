#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/AnimationSystem/DomainData/States/BBBRevolverAnimationState.h"

/** 记录动画实例已经接收的结果 避免每帧重新播放 */
struct FBBBRevolverAnimationDomainState final
{
    /** @return 上次更新动画时记录的状态 */
    const FBBBRevolverAnimationState &ReadRevolverAnimationState() const
    {
        return AnimationState;
    }

private:
    friend class FBBBRevolverPoseProcessor;
    friend class FBBBRevolverAnimationProcessor;
    /** 上一次更新动画的记录 */
    FBBBRevolverAnimationState AnimationState;
};
