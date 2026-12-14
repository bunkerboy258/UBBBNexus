#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ParseSystem/Processors/BBBShotgunParseProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ParseSystem/DomainData/Context/BBBShotgunParseUpdateContext.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/AuthorityFact/Equipment/FBBBShotgunVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/RemoteMessage/Equipment/FBBBShotgunVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunHideLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/AuthorityFact/Equipment/FBBBShotgunEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Fire/FBBBShotgunBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Fire/FBBBShotgunAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Reload/FBBBShotgunLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Reload/FBBBShotgunInterruptReloadLocalControlPacket.h"

namespace
{
    /** 公共输入在调用处构造成具体包. 专属输入直接读取槽内的包. */
    template<typename TPacket, typename TState>
    void ApplyInput(const TPacket &Packet, TState &State, const FBBBShotgunActionState &Permission)
    {
        if (Packet.IsValid() && Packet.CanApply(Permission))
        {
            Packet.Apply(State);
        }
    }
}

void FBBBShotgunParseProcessor::Update(FBBBShotgunParseUpdateContext &Context)
{
    auto &Queue = Context.RuntimeData.Parse.InputState;
    auto &Input = Context.RuntimeData.Action.ActionInputState;
    auto &Action = Context.RuntimeData.Action.ActionState;
    Input.bEquipRequested = false;
    Input.bBlockFireRequested = false;
    Input.bAllowFireRequested = false;
    Input.bPrimaryRequested = false;
    Input.PrimaryPressCount = 0;
    Input.bReloadRequested = false;
    Input.bLoadAmmoRequested = false;
    Input.bInterruptReloadRequested = false;
    Input.bReloadCycleEnded = false;
    Input.bReloadFinishEnded = false;

    // 控制端按原有优先顺序消费本机请求. 显隐变化会影响后续包的许可判断.
    if (Context.bCausal)
    {
        if (Queue.EndContactLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunEndContactLocalControlPacket{{MoveTemp(Queue.EndContactLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.EndActionLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunEndActionLocalControlPacket{{MoveTemp(Queue.EndActionLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.BeginContactLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunBeginContactLocalControlPacket{{MoveTemp(Queue.BeginContactLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.BeginActionLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunBeginActionLocalControlPacket{{MoveTemp(Queue.BeginActionLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.ShowLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunShowLocalControlPacket{}, Action, Action);
        }

        if (Queue.HideLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunHideLocalControlPacket{}, Action, Action);
        }

        if (Queue.EquipLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunEquipLocalControlPacket{}, Input, Action);
        }

        if (Queue.PrimaryLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunPrimaryLocalControlPacket{{Queue.PrimaryLocalControl.Data.PressCount}}, Input, Action);
        }

        if (Queue.SecondaryLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunSecondaryLocalControlPacket{}, Input, Action);
        }

        if (Queue.BlockFireLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunBlockFireLocalControlPacket{}, Input, Action);
        }

        if (Queue.AllowFireLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunAllowFireLocalControlPacket{}, Input, Action);
        }

        if (Queue.LoadAmmoLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunLoadAmmoLocalControlPacket{}, Input, Action);
        }

        if (Queue.InterruptReloadLocalControl.bActive)
        {
            ApplyInput(FBBBShotgunInterruptReloadLocalControlPacket{}, Input, Action);
        }

        // 这一轮的结束通知单独保存 动作处理器还要区分继续播放和中断
        if (Queue.ReloadCycleEnd.bActive)
        {
            ApplyInput(Queue.ReloadCycleEnd.Data, Input, Action);
        }

        Clear(Context.RuntimeData);
        return;
    }

    // 本机操作在上面已经处理并返回 剩下的是镜像要还原的结果
    if (Queue.VisibilityRemoteMessage.bActive)
    {
        ApplyInput(FBBBShotgunVisibilityRemoteMessagePacket{{MoveTemp(Queue.VisibilityRemoteMessage.Data.Hidden), MoveTemp(Queue.VisibilityRemoteMessage.Data.Revisions)}}, Action, Action);
    }

    if (Queue.VisibilityAuthorityFact.bActive)
    {
        ApplyInput(FBBBShotgunVisibilityAuthorityFactPacket{{MoveTemp(Queue.VisibilityAuthorityFact.Data.Hidden), MoveTemp(Queue.VisibilityAuthorityFact.Data.Revisions)}}, Action, Action);
    }

    if (Queue.EquipAuthorityFact.bActive)
    {
        ApplyInput(FBBBShotgunEquipAuthorityFactPacket{}, Input, Action);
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

void FBBBShotgunParseProcessor::Clear(FBBBShotgunRuntimeData &Data)
{
    // 两条身份路径都清空全部槽位. 被拒绝或未选中的输入不能在切换身份后重放.
    Data.Parse.InputState = {};
}
