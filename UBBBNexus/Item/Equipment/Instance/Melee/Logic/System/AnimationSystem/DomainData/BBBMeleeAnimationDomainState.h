#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/AnimationSystem/DomainData/States/BBBMeleeAnimationState.h"
/** 记录动画实例已经接收的结果 避免每帧重新播放 */
struct FBBBMeleeAnimationDomainState final
{
    /** @return Animation领域的Animation状态 */
    const FBBBMeleeAnimationState &ReadMeleeAnimationState() const
    {
        return AnimationState;
    }
private:
    friend class FBBBMeleeAnimationProcessor;
    /** Animation状态 */
    FBBBMeleeAnimationState AnimationState;
};
