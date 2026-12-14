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
    /** 统一检查包内容和动作许可. State 是写入目标 Permission 是检查依据. */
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
    // 基类只把公共输入存到这份黑板. 这里读取公共槽位 构造具体包 再调用 ApplyInput.
    // 无字段请求只读取 bActive. 专属槽位已经保存具体包 可以直接解析.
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

    // 本机输入按顺序处理. 显隐请求直接修改 Action 后续请求会读到新状态.
    if (Context.bCausal)
    {
        if (Queue.EndContactLocalControl.bActive)
        {
            auto &CommonPacket = Queue.EndContactLocalControl.Data;

            FBBBShotgunEndContactLocalControlPacket ShotgunPacket{};
            ShotgunPacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(ShotgunPacket, Input, Action);
        }

        if (Queue.EndActionLocalControl.bActive)
        {
            auto &CommonPacket = Queue.EndActionLocalControl.Data;

            FBBBShotgunEndActionLocalControlPacket ShotgunPacket{};
            ShotgunPacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(ShotgunPacket, Input, Action);
        }

        if (Queue.BeginContactLocalControl.bActive)
        {
            auto &CommonPacket = Queue.BeginContactLocalControl.Data;

            FBBBShotgunBeginContactLocalControlPacket ShotgunPacket{};
            ShotgunPacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(ShotgunPacket, Input, Action);
        }

        if (Queue.BeginActionLocalControl.bActive)
        {
            auto &CommonPacket = Queue.BeginActionLocalControl.Data;

            FBBBShotgunBeginActionLocalControlPacket ShotgunPacket{};
            ShotgunPacket.Tokens = MoveTemp(CommonPacket.Tokens);

            ApplyInput(ShotgunPacket, Input, Action);
        }

        if (Queue.ShowLocalControl.bActive)
        {
            const FBBBShotgunShowLocalControlPacket ShotgunPacket{};
            ApplyInput(ShotgunPacket, Action, Action);
        }

        if (Queue.HideLocalControl.bActive)
        {
            const FBBBShotgunHideLocalControlPacket ShotgunPacket{};
            ApplyInput(ShotgunPacket, Action, Action);
        }

        if (Queue.EquipLocalControl.bActive)
        {
            const FBBBShotgunEquipLocalControlPacket ShotgunPacket{};
            ApplyInput(ShotgunPacket, Input, Action);
        }

        if (Queue.PrimaryLocalControl.bActive)
        {
            // 读取公共包中本轮累计的按下次数.
            const auto &CommonPacket = Queue.PrimaryLocalControl.Data;

            // 具体包只在本次解析中使用 无需再次入槽.
            FBBBShotgunPrimaryLocalControlPacket ShotgunPacket{};
            ShotgunPacket.PressCount = CommonPacket.PressCount;

            // 用当前动作状态检查许可 通过后写入本帧请求.
            ApplyInput(ShotgunPacket, Input, Action);
        }

        if (Queue.SecondaryLocalControl.bActive)
        {
            const FBBBShotgunSecondaryLocalControlPacket ShotgunPacket{};
            ApplyInput(ShotgunPacket, Input, Action);
        }

        if (Queue.BlockFireLocalControl.bActive)
        {
            const FBBBShotgunBlockFireLocalControlPacket ShotgunPacket{};
            ApplyInput(ShotgunPacket, Input, Action);
        }

        if (Queue.AllowFireLocalControl.bActive)
        {
            const FBBBShotgunAllowFireLocalControlPacket ShotgunPacket{};
            ApplyInput(ShotgunPacket, Input, Action);
        }

        if (Queue.LoadAmmoLocalControl.bActive)
        {
            const FBBBShotgunLoadAmmoLocalControlPacket ShotgunPacket{};
            ApplyInput(ShotgunPacket, Input, Action);
        }

        if (Queue.InterruptReloadLocalControl.bActive)
        {
            const FBBBShotgunInterruptReloadLocalControlPacket ShotgunPacket{};
            ApplyInput(ShotgunPacket, Input, Action);
        }

        // 这一轮的结束通知单独保存 动作处理器还要区分继续播放和中断
        if (Queue.ReloadCycleEnd.bActive)
        {
            ApplyInput(Queue.ReloadCycleEnd.Data, Input, Action);
        }

        Clear(Context.RuntimeData);
        return;
    }

    // 镜像只还原接收的结果. 显隐记录和版本号按相同下标配对 一起转交具体包.
    if (Queue.VisibilityRemoteMessage.bActive)
    {
        auto &CommonPacket = Queue.VisibilityRemoteMessage.Data;

        FBBBShotgunVisibilityRemoteMessagePacket ShotgunPacket{};
        ShotgunPacket.Hidden = MoveTemp(CommonPacket.Hidden);
        ShotgunPacket.Revisions = MoveTemp(CommonPacket.Revisions);

        ApplyInput(ShotgunPacket, Action, Action);
    }

    if (Queue.VisibilityAuthorityFact.bActive)
    {
        auto &CommonPacket = Queue.VisibilityAuthorityFact.Data;

        FBBBShotgunVisibilityAuthorityFactPacket ShotgunPacket{};
        ShotgunPacket.Hidden = MoveTemp(CommonPacket.Hidden);
        ShotgunPacket.Revisions = MoveTemp(CommonPacket.Revisions);

        ApplyInput(ShotgunPacket, Action, Action);
    }

    if (Queue.EquipAuthorityFact.bActive)
    {
        const FBBBShotgunEquipAuthorityFactPacket ShotgunPacket{};
        ApplyInput(ShotgunPacket, Input, Action);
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
