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
    /** 统一检查包内容和动作许可. State 是写入目标 Permission 是检查依据. */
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
    // 基类只把公共输入存到这份黑板. 这里读取公共槽位 构造具体包 再调用 ApplyInput.
    // 无字段请求只读取 bActive. 专属槽位已经保存具体包 可以直接解析.
    auto &Queue = Context.RuntimeData.Parse.InputState;
    auto &Input = Context.RuntimeData.Action.InputState;
    auto &Action = Context.RuntimeData.Action.ActionState;
    Input.bPrimary = false;
    Input.bEquip = false;
    Input.BeginActions.Reset();
    Input.EndActions.Reset();
    Input.BeginContacts.Reset();
    Input.EndContacts.Reset();

    // 本机输入按顺序处理. 显隐请求直接修改 Action 后续请求会读到新状态.
    if (Context.bCausal)
    {
        if (Queue.LoadAmmoLocalControl.bActive)
        {
            const FBBBMeleeLoadAmmoLocalControlPacket MeleePacket{};
            ApplyInput(MeleePacket, Input, Action);
        }

        if (Queue.InterruptReloadLocalControl.bActive)
        {
            const FBBBMeleeInterruptReloadLocalControlPacket MeleePacket{};
            ApplyInput(MeleePacket, Input, Action);
        }

        if (Queue.BlockFireLocalControl.bActive)
        {
            const FBBBMeleeBlockFireLocalControlPacket MeleePacket{};
            ApplyInput(MeleePacket, Input, Action);
        }

        if (Queue.AllowFireLocalControl.bActive)
        {
            const FBBBMeleeAllowFireLocalControlPacket MeleePacket{};
            ApplyInput(MeleePacket, Input, Action);
        }

        if (Queue.SecondaryLocalControl.bActive)
        {
            const FBBBMeleeSecondaryLocalControlPacket MeleePacket{};
            ApplyInput(MeleePacket, Input, Action);
        }

        if (Queue.ShowLocalControl.bActive)
        {
            const FBBBMeleeShowLocalControlPacket MeleePacket{};
            ApplyInput(MeleePacket, Action, Action);
        }

        if (Queue.HideLocalControl.bActive)
        {
            const FBBBMeleeHideLocalControlPacket MeleePacket{};
            ApplyInput(MeleePacket, Action, Action);
        }

        if (Queue.EquipLocalControl.bActive)
        {
            const FBBBMeleeEquipLocalControlPacket MeleePacket{};
            ApplyInput(MeleePacket, Input, Action);
        }

        if (Queue.PrimaryLocalControl.bActive)
        {
            // 读取公共包中本轮累计的按下次数.
            const auto &CommonPacket = Queue.PrimaryLocalControl.Data;

            // 具体包只在本次解析中使用 无需再次入槽.
            FBBBMeleePrimaryLocalControlPacket MeleePacket{};
            MeleePacket.PressCount = CommonPacket.PressCount;

            // 用当前动作状态检查许可 通过后写入本帧请求.
            ApplyInput(MeleePacket, Input, Action);
        }

        if (Queue.BeginActionLocalControl.bActive)
        {
            auto &CommonPacket = Queue.BeginActionLocalControl.Data;

            FBBBMeleeBeginActionLocalControlPacket MeleePacket{};
            MeleePacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(MeleePacket, Input, Action);
        }

        if (Queue.BeginContactLocalControl.bActive)
        {
            auto &CommonPacket = Queue.BeginContactLocalControl.Data;

            FBBBMeleeBeginContactLocalControlPacket MeleePacket{};
            MeleePacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(MeleePacket, Input, Action);
        }

        if (Queue.EndContactLocalControl.bActive)
        {
            auto &CommonPacket = Queue.EndContactLocalControl.Data;

            FBBBMeleeEndContactLocalControlPacket MeleePacket{};
            MeleePacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(MeleePacket, Input, Action);
        }

        if (Queue.EndActionLocalControl.bActive)
        {
            auto &CommonPacket = Queue.EndActionLocalControl.Data;

            FBBBMeleeEndActionLocalControlPacket MeleePacket{};
            MeleePacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(MeleePacket, Input, Action);
        }

        Clear(Context.RuntimeData);
        return;
    }

    // 镜像只还原接收的结果. 显隐记录和版本号按相同下标配对 一起转交具体包.
    if (Queue.VisibilityRemoteMessage.bActive)
    {
        auto &CommonPacket = Queue.VisibilityRemoteMessage.Data;

        FBBBMeleeVisibilityRemoteMessagePacket MeleePacket{};
        MeleePacket.Hidden = MoveTemp(CommonPacket.Hidden);
        MeleePacket.Revisions = MoveTemp(CommonPacket.Revisions);

        ApplyInput(MeleePacket, Action, Action);
    }

    if (Queue.VisibilityAuthorityFact.bActive)
    {
        auto &CommonPacket = Queue.VisibilityAuthorityFact.Data;

        FBBBMeleeVisibilityAuthorityFactPacket MeleePacket{};
        MeleePacket.Hidden = MoveTemp(CommonPacket.Hidden);
        MeleePacket.Revisions = MoveTemp(CommonPacket.Revisions);

        ApplyInput(MeleePacket, Action, Action);
    }

    if (Queue.EquipAuthorityFact.bActive)
    {
        const FBBBMeleeEquipAuthorityFactPacket MeleePacket{};
        ApplyInput(MeleePacket, Input, Action);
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
