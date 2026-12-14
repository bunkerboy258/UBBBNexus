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
    State.bReloadCompletedThisFrame = false;

    // 先处理本帧收到的动画通知 再判断是否开始下一次换弹.
    if (Input.bLoadMagazineRequested && State.bIsReloading)
    {
        State.LoadedAmmo = State.AmmoCapacity;
        State.bIsReloading = false;
        State.bReloadCompletedThisFrame = true;
        UE_LOG(LogTemp, Log, TEXT("[BBBRifle] Reload completed Equipment=%s Sequence=%d"),
            *Context.Equipment.GetName(), State.ReloadSequence);
    }

    // 装入与生命周期结束同帧到达时保留装填成功事实 避免把正常完成误判为打断
    if (Input.bInterruptReloadRequested && !State.bReloadCompletedThisFrame)
    {
        FBBBRifleActionLifecycleProcessor::Stop(Context.RuntimeData);
    }

    // 空弹开火请求通过既有输入槽提交换弹 由下一帧正常解析
    if (Input.bPrimaryRequested && State.LoadedAmmo == 0 && !State.bIsReloading
        && !State.bHide && !State.bFireBlocked && !State.bEquippedThisFrame && !Input.bReloadRequested)
    {
        Context.Equipment.SubmitInput(FBBBEquipmentSecondaryLocalControlPacket<>{});
    }

    // 这里登记新动作的开始. 动画和网络在各自更新阶段读取同一序号.
    if (Input.bReloadRequested && !State.bIsReloading && State.LoadedAmmo < State.AmmoCapacity)
    {
        if (ensureMsgf(Context.Definition.CharacterReloadMontage && Context.Definition.EquipmentReloadMontage,
            TEXT("步枪换弹缺少角色或装备蒙太奇")))
        {
            State.bIsReloading = true;
            ++State.ReloadSequence;
        }
    }

}
