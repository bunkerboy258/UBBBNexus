#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleReloadProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/Context/BBBRifleActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleActionLifecycleProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentSecondaryLocalControlPacket.h"

void FBBBRifleReloadProcessor::Update(FBBBRifleActionUpdateContext &Context)
{
    const auto &Input = Context.RuntimeData.Action.ReadRifleActionInputState();
    auto &State = Context.RuntimeData.Action.ActionState;

    // 每帧重新判断一次，避免把上次换弹的结果带到这一帧。
    State.bReloadCompletedThisFrame = false;

    // 动画播到弹匣装好的那一刻，才把弹药数补满。
    if (Input.bLoadMagazineRequested && State.bIsReloading)
    {
        State.LoadedAmmo = State.AmmoCapacity;
        State.bIsReloading = false;
        State.bReloadCompletedThisFrame = true;
        UE_LOG(LogTemp, Log, TEXT("[BBBRifle] Reload completed Equipment=%s Sequence=%d"),
            *Context.Equipment.GetName(), State.ReloadSequence);
    }

    // 换弹动画正常结束和中途打断，都会发来结束通知。
    // 如果这一帧已经装好了弹匣，就算换弹成功，忽略这条结束通知。
    if (Input.bInterruptReloadRequested && !State.bReloadCompletedThisFrame)
    {
        FBBBRifleActionLifecycleProcessor::Stop(Context.RuntimeData);
    }

    // 没子弹时按下开火键，自动请求换弹。
    // 这一帧的输入已经解析完了，所以这条请求要等下一帧才会处理。
    if (Input.bPrimaryRequested && State.LoadedAmmo == 0 && !State.bIsReloading
        && !State.bHide && !State.bFireBlocked && !State.bEquippedThisFrame && !Input.bReloadRequested)
    {
        Context.Equipment.SubmitInput(FBBBEquipmentSecondaryLocalControlPacket<>{});
    }

    // 收到换弹请求时，先确认弹匣没满、当前没在换弹，而且角色和装备的动画都已配置。
    if (Input.bReloadRequested && !State.bIsReloading && State.LoadedAmmo < State.AmmoCapacity)
    {
        if (ensureMsgf(Context.Definition.CharacterReloadMontage && Context.Definition.EquipmentReloadMontage,
            TEXT("步枪换弹缺少角色或装备蒙太奇")))
        {
            State.bIsReloading = true;

            // 每次开始换弹，序号就加一。ReloadAnimationProcessor 据此触发角色和装备的换弹动画。
            ++State.ReloadSequence;
        }
    }
}
