#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterAnimationActionProcessor.h"
#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/Context/BBBCharacterAnimationUpdateContext.h"

void FBBBCharacterAnimationActionProcessor::Update(
    FBBBCharacterAnimationUpdateContext &Context) const
{
    // 让动画实例处理本轮已经交给各槽位的动作
    Context.AnimationInstance.UpdateMontageContributions();
}
