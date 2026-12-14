#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/Processors/BBBRifleReloadAnimationProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/DomainData/Context/BBBRifleAnimationUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/Processors/BBBRiflePresentationProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Animation/BBBRifleAnimInstance.h"

void FBBBRifleReloadAnimationProcessor::Update(FBBBRifleAnimationUpdateContext &Context)
{
    const auto &Action = Context.RuntimeData.Action.ReadRifleActionState();
    auto &State = Context.RuntimeData.Animation.AnimationState;

    // 玩法层已确定换弹开始. 同一帧向角色提交蒙太奇请求 并播放装备蒙太奇.
    const bool bReloadStarted = Action.bIsReloading && (!State.bIsReloading || State.ReloadSequence != Action.ReloadSequence);
    if (bReloadStarted)
    {
        FBBBRiflePresentationProcessor::SubmitCharacterMontage(Context, Context.Definition.CharacterReloadMontage);
        FBBBRiflePresentationProcessor::PlayEquipmentMontage(Context, Context.Definition.EquipmentReloadMontage);
    }

    if (!Action.bIsReloading && State.bIsReloading)
    {
        // 装匣成功后让武器动作自然结束 中断只停止武器自身动画
        if (!Action.bReloadCompletedThisFrame)
        {
            UBBBEquipmentAnimInstance *Animation = Context.Equipment.GetEquipmentAnimationInstance();
            if (Animation && Context.Definition.EquipmentReloadMontage)
            {
                Animation->Montage_Stop(0.1f, Context.Definition.EquipmentReloadMontage);
            }
        }
    }

    // 仅保存换弹动画的观察记录. 持续多帧的同一动作不会重复启动.
    State.ReloadSequence = Action.ReloadSequence;
    State.bIsReloading = Action.bIsReloading;
}

// 卸下装备时停止所有装备蒙太奇 并结束本次观察.
void FBBBRifleReloadAnimationProcessor::Stop(FBBBRifleAnimationUpdateContext &Context)
{
    if (UBBBEquipmentAnimInstance *Animation = Context.Equipment.GetEquipmentAnimationInstance())
    {
        Animation->Montage_Stop(0.1f);
    }

    Context.RuntimeData.Animation.AnimationState.bIsReloading = false;
}
