#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/NetworkSystem/Processors/BBBRifleNetworkProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/NetworkSystem/DomainData/Context/BBBRifleNetworkUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Network/BBBRifleNetworkComponent.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"

void FBBBRifleNetworkProcessor::Update(FBBBRifleNetworkUpdateContext &Context)
{
    auto *Network = Cast<UBBBRifleNetworkComponent>(Context.Equipment.GetNetworkComponent());
    if (!ensureMsgf(Network, TEXT("步枪缺少自身协议组件")))
    {
        return;
    }

    auto &Sent = Context.RuntimeData.Network.ObservationState;
    const auto &Action = Context.RuntimeData.Action.ReadRifleActionState();
    // 主机只转发镜像已经收到的首份状态 避免先发布默认序号再把历史首包当成新射击
    if (!Context.bCausal && Action.FireRevision == 0)
    {
        return;
    }
    const uint64 Generation = Context.Character.GetItemGeneration();
    // 每次重新拿起物品都要发一份当前状态 即使数值和上次放下时相同
    if (Sent.Generation != Generation)
    {
        Sent.Generation = Generation;
        Sent.bPublished = false;
    }

    if (!Sent.bPublished || Sent.bHide != Action.bHide)
    {
        if (!Network->PublishVisibility(Action.bHide))
        {
            return;
        }
        Sent.bHide = Action.bHide;
    }

    if (!Sent.bPublished || Sent.FireSequence != Action.FireSequence)
    {
        if (!Network->PublishFire(Action.FireSequence, Action.bAimedShot, Action.ShotTime))
        {
            return;
        }
        Sent.FireSequence = Action.FireSequence;
    }

    // 序号区分不同动作. 同一序号从进行中变为结束也要发布.
    if (!Sent.bPublished || Sent.ReloadSequence != Action.ReloadSequence || Sent.bReloading != Action.bIsReloading
        || (Action.bIsReloading && Sent.bInserted != Action.bMagazineInserted))
    {
        bool bSent = false;
        if (Action.bIsReloading)
        {
            bSent = Network->PublishReloadStart(Action.ReloadSequence, Action.ReloadPose, Action.ReloadStartTime, Action.bMagazineInserted);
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
        Sent.bInserted = Action.bMagazineInserted;
    }
    // 本次持有的首次发布只有在所有必要消息都被接受后才算完成.
    Sent.bPublished = true;
}
