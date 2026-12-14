#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/Processors/BBBRifleParseProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/DomainData/Context/BBBRifleParseUpdateContext.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Equipment/FBBBRifleVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Equipment/FBBBRifleVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleHideLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Equipment/FBBBRifleEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRiflePrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Fire/FBBBRifleBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Fire/FBBBRifleAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Reload/FBBBRifleLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Reload/FBBBRifleInterruptReloadLocalControlPacket.h"

namespace
{
    /** 公共输入在调用处构造成具体包. 专属输入直接读取槽内的包. */
    template<typename TPacket, typename TState>
    void ApplyInput(const TPacket &Packet, TState &State, const FBBBRifleActionState &Permission)
    {
        if (Packet.IsValid() && Packet.CanApply(Permission))
        {
            Packet.Apply(State);
        }
    }
}

void FBBBRifleParseProcessor::Update(FBBBRifleParseUpdateContext &Context)
{
    auto &Queue = Context.RuntimeData.Parse.InputState;
    auto &Input = Context.RuntimeData.Action.ActionInputState;
    auto &Action = Context.RuntimeData.Action.ActionState;
    // 重置上轮的单次请求. 跨帧动作结果仍保留在 Action 中.
    Input.bEquipRequested = false;
    Input.bBlockFireRequested = false;
    Input.bAllowFireRequested = false;
    Input.bPrimaryRequested = false;
    Input.PrimaryPressCount = 0;
    Input.bReloadRequested = false;
    Input.bLoadMagazineRequested = false;
    Input.bInterruptReloadRequested = false;

    // 控制端按原有优先顺序消费本机请求. 显隐变化会影响后续包的许可判断.
    if (Context.bCausal)
    {
        if (Queue.EndContactLocalControl.bActive)
        {
            ApplyInput(FBBBRifleEndContactLocalControlPacket{{MoveTemp(Queue.EndContactLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.EndActionLocalControl.bActive)
        {
            ApplyInput(FBBBRifleEndActionLocalControlPacket{{MoveTemp(Queue.EndActionLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.BeginContactLocalControl.bActive)
        {
            ApplyInput(FBBBRifleBeginContactLocalControlPacket{{MoveTemp(Queue.BeginContactLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.BeginActionLocalControl.bActive)
        {
            ApplyInput(FBBBRifleBeginActionLocalControlPacket{{MoveTemp(Queue.BeginActionLocalControl.Data.Tokens)}}, Input, Action);
        }

        // 先处理显示再处理隐藏. 后续请求按最终可见性检查.
        if (Queue.ShowLocalControl.bActive)
        {
            ApplyInput(FBBBRifleShowLocalControlPacket{}, Action, Action);
        }

        if (Queue.HideLocalControl.bActive)
        {
            ApplyInput(FBBBRifleHideLocalControlPacket{}, Action, Action);
        }

        if (Queue.EquipLocalControl.bActive)
        {
            ApplyInput(FBBBRifleEquipLocalControlPacket{}, Input, Action);
        }

        if (Queue.PrimaryLocalControl.bActive)
        {
            ApplyInput(FBBBRiflePrimaryLocalControlPacket{{Queue.PrimaryLocalControl.Data.PressCount}}, Input, Action);
        }

        if (Queue.SecondaryLocalControl.bActive)
        {
            ApplyInput(FBBBRifleSecondaryLocalControlPacket{}, Input, Action);
        }

        if (Queue.BlockFireLocalControl.bActive)
        {
            ApplyInput(FBBBRifleBlockFireLocalControlPacket{}, Input, Action);
        }

        if (Queue.AllowFireLocalControl.bActive)
        {
            ApplyInput(FBBBRifleAllowFireLocalControlPacket{}, Input, Action);
        }

        if (Queue.LoadAmmoLocalControl.bActive)
        {
            ApplyInput(FBBBRifleLoadAmmoLocalControlPacket{}, Input, Action);
        }

        if (Queue.InterruptReloadLocalControl.bActive)
        {
            ApplyInput(FBBBRifleInterruptReloadLocalControlPacket{}, Input, Action);
        }

        Clear(Context.RuntimeData);
        return;
    }

    // 本机操作在上面已经处理并返回 剩下的是镜像要还原的结果
    if (Queue.VisibilityRemoteMessage.bActive)
    {
        ApplyInput(FBBBRifleVisibilityRemoteMessagePacket{{MoveTemp(Queue.VisibilityRemoteMessage.Data.Hidden), MoveTemp(Queue.VisibilityRemoteMessage.Data.Revisions)}}, Action, Action);
    }

    if (Queue.VisibilityAuthorityFact.bActive)
    {
        ApplyInput(FBBBRifleVisibilityAuthorityFactPacket{{MoveTemp(Queue.VisibilityAuthorityFact.Data.Hidden), MoveTemp(Queue.VisibilityAuthorityFact.Data.Revisions)}}, Action, Action);
    }

    if (Queue.EquipAuthorityFact.bActive)
    {
        ApplyInput(FBBBRifleEquipAuthorityFactPacket{}, Input, Action);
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

void FBBBRifleParseProcessor::Clear(FBBBRifleRuntimeData &Data)
{
    // 两条身份路径都清空全部槽位. 被拒绝或未选中的输入不能在切换身份后重放.
    Data.Parse.InputState = {};
}
