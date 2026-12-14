#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ParseSystem/Processors/BBBMinigunParseProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ParseSystem/DomainData/Context/BBBMinigunParseUpdateContext.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Equipment/FBBBMinigunVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/RemoteMessage/Equipment/FBBBMinigunVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunHideLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Equipment/FBBBMinigunEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Fire/FBBBMinigunBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Fire/FBBBMinigunAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Reload/FBBBMinigunLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Reload/FBBBMinigunInterruptReloadLocalControlPacket.h"

namespace
{
    /** 公共输入在调用处构造成具体包. 专属输入直接读取槽内的包. */
    template<typename TPacket, typename TState>
    void ApplyInput(const TPacket &Packet, TState &State, const FBBBMinigunActionState &Permission)
    {
        if (Packet.IsValid() && Packet.CanApply(Permission))
        {
            Packet.Apply(State);
        }
    }
}

void FBBBMinigunParseProcessor::Update(FBBBMinigunParseUpdateContext &Context)
{
    auto &Queue = Context.RuntimeData.Parse.InputState;
    auto &Input = Context.RuntimeData.Action.ActionInputState;
    auto &Action = Context.RuntimeData.Action.ActionState;
    Input.bEquipRequested = false;
    Input.bBlockFireRequested = false;
    Input.bAllowFireRequested = false;
    Input.bPrimaryRequested = false;
    Input.bReloadRequested = false;
    Input.bLoadMagazineRequested = false;
    Input.bInterruptReloadRequested = false;

    // 控制端按原有优先顺序消费本机请求. 显隐变化会影响后续包的许可判断.
    if (Context.bCausal)
    {
        if (Queue.EndContactLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunEndContactLocalControlPacket{{MoveTemp(Queue.EndContactLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.EndActionLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunEndActionLocalControlPacket{{MoveTemp(Queue.EndActionLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.BeginContactLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunBeginContactLocalControlPacket{{MoveTemp(Queue.BeginContactLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.BeginActionLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunBeginActionLocalControlPacket{{MoveTemp(Queue.BeginActionLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.ShowLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunShowLocalControlPacket{}, Action, Action);
        }

        if (Queue.HideLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunHideLocalControlPacket{}, Action, Action);
        }

        if (Queue.EquipLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunEquipLocalControlPacket{}, Input, Action);
        }

        if (Queue.PrimaryLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunPrimaryLocalControlPacket{{Queue.PrimaryLocalControl.Data.PressCount}}, Input, Action);
        }

        if (Queue.SecondaryLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunSecondaryLocalControlPacket{}, Input, Action);
        }

        if (Queue.BlockFireLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunBlockFireLocalControlPacket{}, Input, Action);
        }

        if (Queue.AllowFireLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunAllowFireLocalControlPacket{}, Input, Action);
        }

        if (Queue.LoadAmmoLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunLoadAmmoLocalControlPacket{}, Input, Action);
        }

        if (Queue.InterruptReloadLocalControl.bActive)
        {
            ApplyInput(FBBBMinigunInterruptReloadLocalControlPacket{}, Input, Action);
        }

        Clear(Context.RuntimeData);
        return;
    }

    // 本机操作在上面已经处理并返回 剩下的是镜像要还原的结果
    if (Queue.VisibilityRemoteMessage.bActive)
    {
        ApplyInput(FBBBMinigunVisibilityRemoteMessagePacket{{MoveTemp(Queue.VisibilityRemoteMessage.Data.Hidden), MoveTemp(Queue.VisibilityRemoteMessage.Data.Revisions)}}, Action, Action);
    }

    if (Queue.VisibilityAuthorityFact.bActive)
    {
        ApplyInput(FBBBMinigunVisibilityAuthorityFactPacket{{MoveTemp(Queue.VisibilityAuthorityFact.Data.Hidden), MoveTemp(Queue.VisibilityAuthorityFact.Data.Revisions)}}, Action, Action);
    }

    if (Queue.EquipAuthorityFact.bActive)
    {
        ApplyInput(FBBBMinigunEquipAuthorityFactPacket{}, Input, Action);
    }

    if (Queue.RemoteSpin.bActive)
    {
        ApplyInput(Queue.RemoteSpin.Data, Action, Action);
    }

    if (Queue.AuthoritySpin.bActive)
    {
        ApplyInput(Queue.AuthoritySpin.Data, Action, Action);
    }

    if (Queue.RemoteFire.bActive)
    {
        ApplyInput(Queue.RemoteFire.Data, Action, Action);
    }

    if (Queue.RemoteReloadStart.bActive)
    {
        ApplyInput(Queue.RemoteReloadStart.Data, Action, Action);
    }

    if (Queue.RemoteReloadEnd.bActive)
    {
        ApplyInput(Queue.RemoteReloadEnd.Data, Action, Action);
    }

    if (Queue.AuthorityFire.bActive)
    {
        ApplyInput(Queue.AuthorityFire.Data, Action, Action);
    }

    if (Queue.AuthorityReloadStart.bActive)
    {
        ApplyInput(Queue.AuthorityReloadStart.Data, Action, Action);
    }

    if (Queue.AuthorityReloadEnd.bActive)
    {
        ApplyInput(Queue.AuthorityReloadEnd.Data, Action, Action);
    }

    Clear(Context.RuntimeData);
}

void FBBBMinigunParseProcessor::Clear(FBBBMinigunRuntimeData &Data)
{
    // 两条身份路径都清空全部槽位. 被拒绝或未选中的输入不能在切换身份后重放.
    Data.Parse.InputState = {};
}
