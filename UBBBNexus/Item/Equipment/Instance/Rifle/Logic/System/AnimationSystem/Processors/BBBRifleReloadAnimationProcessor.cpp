#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/Processors/BBBRifleReloadAnimationProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/DomainData/Context/BBBRifleAnimationUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/Processors/BBBRiflePresentationProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Animation/BBBRifleAnimInstance.h"

#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Animation/AnimMontage.h"

void FBBBRifleReloadAnimationProcessor::Update(FBBBRifleAnimationUpdateContext &Context)
{
    const auto &Action = Context.RuntimeData.Action.ReadRifleActionState();
    auto &State = Context.RuntimeData.Animation.AnimationState;

    // 玩法层已确定换弹开始. 同一帧向角色提交蒙太奇请求 并播放装备蒙太奇.
    const bool bReloadStarted = Action.bIsReloading && (!State.bIsReloading || State.ReloadSequence != Action.ReloadSequence);
    if (bReloadStarted)
    {
        UAnimMontage *Body = Context.Definition.BodyReload(Action.ReloadPose);
        UAnimMontage *Weapon = Context.Definition.WeaponReload(Action.ReloadPose);
        const float Entry = FMath::Max(0.0, Context.Character.GetActionTime() - Action.ReloadStartTime);
        if (Body && Weapon && Entry < Body->GetPlayLength() && Entry < Weapon->GetPlayLength())
        {
            FBBBRiflePresentationProcessor::SubmitCharacterMontage(Context, Body);
            FBBBRiflePresentationProcessor::PlayEquipmentMontage(Context, Weapon, Entry);
        }
    }

    if (!Action.bIsReloading && State.bIsReloading)
    {
        // 装匣成功后让武器动作自然结束 中断只停止武器自身动画
        if (!Action.bReloadCompletedThisFrame)
        {
            UBBBEquipmentAnimInstance *Animation = Context.Equipment.GetEquipmentAnimationInstance();
            if (Animation && Context.Definition.WeaponReload(Action.ReloadPose))
            {
                Animation->Montage_Stop(0.1f, Context.Definition.WeaponReload(Action.ReloadPose));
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
