#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterAnimationMontageProcessor.h"

#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "Animation/AnimMontage.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/Context/BBBCharacterAnimationUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterAnimationMontageState.h"

void FBBBCharacterAnimationMontageProcessor::Update(
    FBBBCharacterAnimationUpdateContext &Context) const
{
    FBBBCharacterAnimationMontageState &MontageState = Context.AnimationMontageState;

    // 没有请求就跳过这个槽 收到空引用也是一次请求
    // 把这次请求取走 免得下一帧又交给动画实例一次
    const auto ConsumeRequest = [&Context](
        TObjectPtr<UAnimMontage> &MontageRequest,
        bool &bRequestPending,
        const FName SlotName)
    {
        if (!bRequestPending)
        {
            return;
        }

        UAnimMontage *RequestedMontage = MontageRequest.Get();
        MontageRequest = nullptr;
        bRequestPending = false;
        Context.AnimationInstance.RegisterMontageContribution(SlotName, RequestedMontage);
    };

    ConsumeRequest(
        MontageState.FullBodyMontageRequest,
        MontageState.bFullBodyMontageRequestPending,
        BBBCharacterMontageSlots::FullBody);
    ConsumeRequest(
        MontageState.UpperBodyMontageRequest,
        MontageState.bUpperBodyMontageRequestPending,
        BBBCharacterMontageSlots::UpperBody);
    ConsumeRequest(
        MontageState.FullBodyAdditivePreAimMontageRequest,
        MontageState.bFullBodyAdditivePreAimMontageRequestPending,
        BBBCharacterMontageSlots::FullBodyAdditivePreAim);
    ConsumeRequest(
        MontageState.UpperBodyAdditiveMontageRequest,
        MontageState.bUpperBodyAdditiveMontageRequestPending,
        BBBCharacterMontageSlots::UpperBodyAdditive);
    ConsumeRequest(
        MontageState.AdditiveHitReactMontageRequest,
        MontageState.bAdditiveHitReactMontageRequestPending,
        BBBCharacterMontageSlots::AdditiveHitReact);
}
