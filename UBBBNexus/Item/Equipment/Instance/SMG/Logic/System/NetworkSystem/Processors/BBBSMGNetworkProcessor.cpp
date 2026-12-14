#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/NetworkSystem/Processors/BBBSMGNetworkProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/NetworkSystem/DomainData/Context/BBBSMGNetworkUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/RuntimeData/BBBSMGRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/BBBSMGEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Network/BBBSMGNetworkComponent.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"

void FBBBSMGNetworkProcessor::Update(FBBBSMGNetworkUpdateContext &Context)
{
    auto *Network = Cast<UBBBSMGNetworkComponent>(Context.Equipment.GetNetworkComponent());
    if (!ensureMsgf(Network, TEXT("冲锋枪缺少自身协议组件")))
    {
        return;
    }

    auto &Sent = Context.RuntimeData.Network.ObservationState;
    const auto &Action = Context.RuntimeData.Action.ReadSMGActionState();
    const uint64 Generation = Context.Character.GetItemGeneration();
    // 每次重新拿起物品都要发一份当前状态 即使数值和上次放下时相同
    if (Sent.Generation != Generation)
    {
        Sent.Generation = Generation;
        Sent.bPublished = false;
    }

    if (!Sent.bPublished || Sent.bHide != Action.bHide)
    {
        if (!Network->PublishVisibility(Action.bHide)) return;
        Sent.bHide = Action.bHide;
    }

    if (!Sent.bPublished || Sent.FireSequence != Action.FireSequence)
    {
        if (!Network->PublishFire(Action.FireSequence))
        {
            return;
        }
        Sent.FireSequence = Action.FireSequence;
    }

    if (!Sent.bPublished || Sent.ReloadSequence != Action.ReloadSequence || Sent.bReloading != Action.bIsReloading)
    {
        bool bSent = false;
        if (Action.bIsReloading)
        {
            bSent = Network->PublishReloadStart(Action.ReloadSequence);
        }
        if (!Action.bIsReloading)
        {
            bSent = Network->PublishReloadEnd(Action.ReloadSequence, Action.bReloadCompletedThisFrame);
        }
        if (!bSent)
        {
            return;
        }
        Sent.ReloadSequence = Action.ReloadSequence;
        Sent.bReloading = Action.bIsReloading;
    }
    Sent.bPublished = true;
}
