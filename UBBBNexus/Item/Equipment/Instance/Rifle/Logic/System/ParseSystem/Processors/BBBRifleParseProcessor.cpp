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
    /** 统一检查包内容和动作许可. State 是写入目标 Permission 是检查依据. */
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
    // 基类只把公共输入存到这份黑板. 这里读取公共槽位 构造具体包 再调用 ApplyInput.
    // 无字段请求只读取 bActive. 专属槽位已经保存具体包 可以直接解析.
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

    // 本机输入按顺序处理. 显隐请求直接修改 Action 后续请求会读到新状态.
    if (Context.bCausal)
    {
        if (Queue.EndContactLocalControl.bActive)
        {
            auto &CommonPacket = Queue.EndContactLocalControl.Data;

            FBBBRifleEndContactLocalControlPacket RiflePacket{};
            RiflePacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(RiflePacket, Input, Action);
        }

        if (Queue.EndActionLocalControl.bActive)
        {
            auto &CommonPacket = Queue.EndActionLocalControl.Data;

            FBBBRifleEndActionLocalControlPacket RiflePacket{};
            RiflePacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(RiflePacket, Input, Action);
        }

        if (Queue.BeginContactLocalControl.bActive)
        {
            auto &CommonPacket = Queue.BeginContactLocalControl.Data;

            FBBBRifleBeginContactLocalControlPacket RiflePacket{};
            RiflePacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(RiflePacket, Input, Action);
        }

        if (Queue.BeginActionLocalControl.bActive)
        {
            auto &CommonPacket = Queue.BeginActionLocalControl.Data;

            FBBBRifleBeginActionLocalControlPacket RiflePacket{};
            RiflePacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(RiflePacket, Input, Action);
        }

        // 先处理显示再处理隐藏. 后续请求按最终可见性检查.
        if (Queue.ShowLocalControl.bActive)
        {
            const FBBBRifleShowLocalControlPacket RiflePacket{};
            ApplyInput(RiflePacket, Action, Action);
        }

        if (Queue.HideLocalControl.bActive)
        {
            const FBBBRifleHideLocalControlPacket RiflePacket{};
            ApplyInput(RiflePacket, Action, Action);
        }

        if (Queue.EquipLocalControl.bActive)
        {
            const FBBBRifleEquipLocalControlPacket RiflePacket{};
            ApplyInput(RiflePacket, Input, Action);
        }

        if (Queue.PrimaryLocalControl.bActive)
        {
            // 读取公共包中本轮累计的按下次数.
            const auto &CommonPacket = Queue.PrimaryLocalControl.Data;

            // 具体包只在本次解析中使用 无需再次入槽.
            FBBBRiflePrimaryLocalControlPacket RiflePacket{};
            RiflePacket.PressCount = CommonPacket.PressCount;

            // 用当前动作状态检查许可 通过后写入本帧请求.
            ApplyInput(RiflePacket, Input, Action);
        }

        if (Queue.SecondaryLocalControl.bActive)
        {
            const FBBBRifleSecondaryLocalControlPacket RiflePacket{};
            ApplyInput(RiflePacket, Input, Action);
        }

        if (Queue.BlockFireLocalControl.bActive)
        {
            const FBBBRifleBlockFireLocalControlPacket RiflePacket{};
            ApplyInput(RiflePacket, Input, Action);
        }

        if (Queue.AllowFireLocalControl.bActive)
        {
            const FBBBRifleAllowFireLocalControlPacket RiflePacket{};
            ApplyInput(RiflePacket, Input, Action);
        }

        if (Queue.LoadAmmoLocalControl.bActive)
        {
            const FBBBRifleLoadAmmoLocalControlPacket RiflePacket{};
            ApplyInput(RiflePacket, Input, Action);
        }

        if (Queue.InterruptReloadLocalControl.bActive)
        {
            const FBBBRifleInterruptReloadLocalControlPacket RiflePacket{};
            ApplyInput(RiflePacket, Input, Action);
        }

        Clear(Context.RuntimeData);
        return;
    }

    // 镜像只还原接收的结果. 显隐记录和版本号按相同下标配对 一起转交具体包.
    if (Queue.VisibilityRemoteMessage.bActive)
    {
        auto &CommonPacket = Queue.VisibilityRemoteMessage.Data;

        FBBBRifleVisibilityRemoteMessagePacket RiflePacket{};
        RiflePacket.Hidden = MoveTemp(CommonPacket.Hidden);
        RiflePacket.Revisions = MoveTemp(CommonPacket.Revisions);

        ApplyInput(RiflePacket, Action, Action);
    }

    if (Queue.VisibilityAuthorityFact.bActive)
    {
        auto &CommonPacket = Queue.VisibilityAuthorityFact.Data;

        FBBBRifleVisibilityAuthorityFactPacket RiflePacket{};
        RiflePacket.Hidden = MoveTemp(CommonPacket.Hidden);
        RiflePacket.Revisions = MoveTemp(CommonPacket.Revisions);

        ApplyInput(RiflePacket, Action, Action);
    }

    if (Queue.EquipAuthorityFact.bActive)
    {
        const FBBBRifleEquipAuthorityFactPacket RiflePacket{};
        ApplyInput(RiflePacket, Input, Action);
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
