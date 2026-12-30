#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterAnimationMontageProcessor.h"

#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "Animation/AnimMontage.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentDefinition.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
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
        float Entry = 0.0f;
        const auto *Equipment = Context.Character.GetHeldEquipment();
        if (Equipment && RequestedMontage && SlotName == BBBCharacterMontageSlots::UpperBody)
        {
            // 对齐本次动作的真实进度 迟到时不从头重放 也不把动作时间保存在槽位
            double StartedAt = Context.WorldState.ActionTime;
            const auto &Hand = Context.InteractionSelectionState.HandAction;
            const auto *Definition = Equipment->GetDefinition();
            if (Definition && Definition->CharacterMotionSet)
            {
                const auto &Pose = Definition->CharacterMotionSet->Posture(Hand.bCrouched, Hand.bShouldered);
                if (Pose.Draw == RequestedMontage || Pose.Stow == RequestedMontage)
                {
                    if (!Hand.IsActive() || Hand.bDrawing != (Pose.Draw == RequestedMontage))
                    {
                        return;
                    }
                    StartedAt = Hand.StartTime;
                }
            }
            if (!Equipment->ResolveCharacterActionStart(*RequestedMontage, StartedAt))
            {
                return;
            }
            // 角色在本帧网格更新前接入 装备在上一帧网格更新后接入 避免人物多走一帧
            const double Age = Context.WorldState.ActionTime - StartedAt;
            if (Age >= RequestedMontage->GetPlayLength())
            {
                return;
            }
            Entry = FMath::Max(0.0, Age - Context.WorldState.FrameDeltaSeconds);
        }
        Context.AnimationInstance.RegisterMontageContribution(SlotName, RequestedMontage, Entry);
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
