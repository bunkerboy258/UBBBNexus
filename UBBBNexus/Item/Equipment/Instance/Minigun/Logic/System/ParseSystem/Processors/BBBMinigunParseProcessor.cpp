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
    /** 统一检查包内容和动作许可. State 是写入目标 Permission 是检查依据. */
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
    // 基类只把公共输入存到这份黑板. 这里读取公共槽位 构造具体包 再调用 ApplyInput.
    // 无字段请求只读取 bActive. 专属槽位已经保存具体包 可以直接解析.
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

    // 本机输入按顺序处理. 显隐请求直接修改 Action 后续请求会读到新状态.
    if (Context.bCausal)
    {
        if (Queue.EndContactLocalControl.bActive)
        {
            auto &CommonPacket = Queue.EndContactLocalControl.Data;

            FBBBMinigunEndContactLocalControlPacket MinigunPacket{};
            MinigunPacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(MinigunPacket, Input, Action);
        }

        if (Queue.EndActionLocalControl.bActive)
        {
            auto &CommonPacket = Queue.EndActionLocalControl.Data;

            FBBBMinigunEndActionLocalControlPacket MinigunPacket{};
            MinigunPacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(MinigunPacket, Input, Action);
        }

        if (Queue.BeginContactLocalControl.bActive)
        {
            auto &CommonPacket = Queue.BeginContactLocalControl.Data;

            FBBBMinigunBeginContactLocalControlPacket MinigunPacket{};
            MinigunPacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(MinigunPacket, Input, Action);
        }

        if (Queue.BeginActionLocalControl.bActive)
        {
            auto &CommonPacket = Queue.BeginActionLocalControl.Data;

            FBBBMinigunBeginActionLocalControlPacket MinigunPacket{};
            MinigunPacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(MinigunPacket, Input, Action);
        }

        if (Queue.ShowLocalControl.bActive)
        {
            const FBBBMinigunShowLocalControlPacket MinigunPacket{};
            ApplyInput(MinigunPacket, Action, Action);
        }

        if (Queue.HideLocalControl.bActive)
        {
            const FBBBMinigunHideLocalControlPacket MinigunPacket{};
            ApplyInput(MinigunPacket, Action, Action);
        }

        if (Queue.EquipLocalControl.bActive)
        {
            const FBBBMinigunEquipLocalControlPacket MinigunPacket{};
            ApplyInput(MinigunPacket, Input, Action);
        }

        if (Queue.PrimaryLocalControl.bActive)
        {
            // 读取公共包中本轮累计的按下次数.
            const auto &CommonPacket = Queue.PrimaryLocalControl.Data;

            // 具体包只在本次解析中使用 无需再次入槽.
            FBBBMinigunPrimaryLocalControlPacket MinigunPacket{};
            MinigunPacket.PressCount = CommonPacket.PressCount;

            // 用当前动作状态检查许可 通过后写入本帧请求.
            ApplyInput(MinigunPacket, Input, Action);
        }

        if (Queue.SecondaryLocalControl.bActive)
        {
            const FBBBMinigunSecondaryLocalControlPacket MinigunPacket{};
            ApplyInput(MinigunPacket, Input, Action);
        }

        if (Queue.BlockFireLocalControl.bActive)
        {
            const FBBBMinigunBlockFireLocalControlPacket MinigunPacket{};
            ApplyInput(MinigunPacket, Input, Action);
        }

        if (Queue.AllowFireLocalControl.bActive)
        {
            const FBBBMinigunAllowFireLocalControlPacket MinigunPacket{};
            ApplyInput(MinigunPacket, Input, Action);
        }

        if (Queue.LoadAmmoLocalControl.bActive)
        {
            const FBBBMinigunLoadAmmoLocalControlPacket MinigunPacket{};
            ApplyInput(MinigunPacket, Input, Action);
        }

        if (Queue.InterruptReloadLocalControl.bActive)
        {
            const FBBBMinigunInterruptReloadLocalControlPacket MinigunPacket{};
            ApplyInput(MinigunPacket, Input, Action);
        }

        Clear(Context.RuntimeData);
        return;
    }

    // 镜像只还原接收的结果. 显隐记录和版本号按相同下标配对 一起转交具体包.
    if (Queue.VisibilityRemoteMessage.bActive)
    {
        auto &CommonPacket = Queue.VisibilityRemoteMessage.Data;

        FBBBMinigunVisibilityRemoteMessagePacket MinigunPacket{};
        MinigunPacket.Hidden = MoveTemp(CommonPacket.Hidden);
        MinigunPacket.Revisions = MoveTemp(CommonPacket.Revisions);

        ApplyInput(MinigunPacket, Action, Action);
    }

    if (Queue.VisibilityAuthorityFact.bActive)
    {
        auto &CommonPacket = Queue.VisibilityAuthorityFact.Data;

        FBBBMinigunVisibilityAuthorityFactPacket MinigunPacket{};
        MinigunPacket.Hidden = MoveTemp(CommonPacket.Hidden);
        MinigunPacket.Revisions = MoveTemp(CommonPacket.Revisions);

        ApplyInput(MinigunPacket, Action, Action);
    }

    if (Queue.EquipAuthorityFact.bActive)
    {
        const FBBBMinigunEquipAuthorityFactPacket MinigunPacket{};
        ApplyInput(MinigunPacket, Input, Action);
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
