#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ParseSystem/Processors/BBBMeleeParseProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ParseSystem/DomainData/Context/BBBMeleeParseUpdateContext.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Reload/FBBBMeleeLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Reload/FBBBMeleeInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Fire/FBBBMeleeBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Fire/FBBBMeleeAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/AuthorityFact/Equipment/FBBBMeleeVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/RemoteMessage/Equipment/FBBBMeleeVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeHideLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/AuthorityFact/Equipment/FBBBMeleeEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleePrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeEndActionLocalControlPacket.h"

namespace
{
    /** 公共输入在调用处构造成具体包. 专属输入直接读取槽内的包. */
    template<typename TPacket, typename TState>
    void ApplyInput(const TPacket &Packet, TState &State, const FBBBMeleeActionState &Permission)
    {
        if (Packet.IsValid() && Packet.CanApply(Permission))
        {
            Packet.Apply(State);
        }
    }
}

void FBBBMeleeParseProcessor::Update(FBBBMeleeParseUpdateContext &Context)
{
    auto &Queue = Context.RuntimeData.Parse.InputState;
    auto &Input = Context.RuntimeData.Action.InputState;
    auto &Action = Context.RuntimeData.Action.ActionState;
    Input.bPrimary = false;
    Input.bEquip = false;
    Input.BeginActions.Reset();
    Input.EndActions.Reset();
    Input.BeginContacts.Reset();
    Input.EndContacts.Reset();

    // 控制端按原有优先顺序消费本机请求. 显隐变化会影响后续包的许可判断.
    if (Context.bCausal)
    {
        if (Queue.LoadAmmoLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeLoadAmmoLocalControlPacket{}, Input, Action);
        }

        if (Queue.InterruptReloadLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeInterruptReloadLocalControlPacket{}, Input, Action);
        }

        if (Queue.BlockFireLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeBlockFireLocalControlPacket{}, Input, Action);
        }

        if (Queue.AllowFireLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeAllowFireLocalControlPacket{}, Input, Action);
        }

        if (Queue.SecondaryLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeSecondaryLocalControlPacket{}, Input, Action);
        }

        if (Queue.ShowLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeShowLocalControlPacket{}, Action, Action);
        }

        if (Queue.HideLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeHideLocalControlPacket{}, Action, Action);
        }

        if (Queue.EquipLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeEquipLocalControlPacket{}, Input, Action);
        }

        if (Queue.PrimaryLocalControl.bActive)
        {
            ApplyInput(FBBBMeleePrimaryLocalControlPacket{{Queue.PrimaryLocalControl.Data.PressCount}}, Input, Action);
        }

        if (Queue.BeginActionLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeBeginActionLocalControlPacket{{MoveTemp(Queue.BeginActionLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.BeginContactLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeBeginContactLocalControlPacket{{MoveTemp(Queue.BeginContactLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.EndContactLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeEndContactLocalControlPacket{{MoveTemp(Queue.EndContactLocalControl.Data.Tokens)}}, Input, Action);
        }

        if (Queue.EndActionLocalControl.bActive)
        {
            ApplyInput(FBBBMeleeEndActionLocalControlPacket{{MoveTemp(Queue.EndActionLocalControl.Data.Tokens)}}, Input, Action);
        }

        Clear(Context.RuntimeData);
        return;
    }

    // 本机操作在上面已经处理并返回 剩下的是镜像要还原的结果
    if (Queue.VisibilityRemoteMessage.bActive)
    {
        ApplyInput(FBBBMeleeVisibilityRemoteMessagePacket{{MoveTemp(Queue.VisibilityRemoteMessage.Data.Hidden), MoveTemp(Queue.VisibilityRemoteMessage.Data.Revisions)}}, Action, Action);
    }

    if (Queue.VisibilityAuthorityFact.bActive)
    {
        ApplyInput(FBBBMeleeVisibilityAuthorityFactPacket{{MoveTemp(Queue.VisibilityAuthorityFact.Data.Hidden), MoveTemp(Queue.VisibilityAuthorityFact.Data.Revisions)}}, Action, Action);
    }

    if (Queue.EquipAuthorityFact.bActive)
    {
        ApplyInput(FBBBMeleeEquipAuthorityFactPacket{}, Input, Action);
    }

    if (Queue.RemoteAttackStart.bActive)
    {
        ApplyInput(Queue.RemoteAttackStart.Data, Action, Action);
    }

    if (Queue.RemoteAttackEnd.bActive)
    {
        ApplyInput(Queue.RemoteAttackEnd.Data, Action, Action);
    }

    if (Queue.AuthorityAttackStart.bActive)
    {
        ApplyInput(Queue.AuthorityAttackStart.Data, Action, Action);
    }

    if (Queue.AuthorityAttackEnd.bActive)
    {
        ApplyInput(Queue.AuthorityAttackEnd.Data, Action, Action);
    }

    Clear(Context.RuntimeData);
}

void FBBBMeleeParseProcessor::Clear(FBBBMeleeRuntimeData &Data)
{
    // 两条身份路径都清空全部槽位. 被拒绝或未选中的输入不能在切换身份后重放.
    Data.Parse.InputState = {};
}
