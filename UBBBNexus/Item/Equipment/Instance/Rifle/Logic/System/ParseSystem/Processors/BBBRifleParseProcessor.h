#pragma once

#include <type_traits>

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"

struct FBBBRifleParseUpdateContext;

/** Submit 按包类型合并到固定槽位. Update 按角色控制身份消费槽位. Clear 结束本轮输入. */
class FBBBRifleParseProcessor final
{
public:
    /** @param Context	本轮装备数据和控制身份 @return 无 处理收到的输入 */
    static void Update(FBBBRifleParseUpdateContext &Context);

    /** @param Data	当前装备的运行数据 @return 无 清空等待解析的输入 */
    static void Clear(FBBBRifleRuntimeData &Data);

    /**
     * @param Data		接收输入的装备数据
     * @param Packet	本次提交的包
     * @return 无 按包的类型找到对应的输入槽
     */
    template<typename TPacket>
    static void Submit(FBBBRifleRuntimeData &Data, TPacket Packet)
    {
        // 包的类型决定用哪个槽 按键次数累加 动画通知按收到的顺序保留编号
        auto &Slot = Select(Data.Parse.InputState, Packet);
        if constexpr (std::is_same_v<TPacket, FBBBRiflePrimaryLocalControlPacket>)
        {
            if (!Slot.bActive)
            {
                Slot.Packet.PressCount = 0;
            }
            Slot.Packet.PressCount += Packet.PressCount;
        }
        if constexpr (!std::is_same_v<TPacket, FBBBRiflePrimaryLocalControlPacket>)
        {
            if constexpr (std::is_same_v<TPacket, FBBBRifleEndContactLocalControlPacket>)
            {
                Slot.Packet.Tokens.Append(Packet.Tokens);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBRifleEndActionLocalControlPacket>)
            {
                Slot.Packet.Tokens.Append(Packet.Tokens);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBRifleBeginContactLocalControlPacket>)
            {
                Slot.Packet.Tokens.Append(Packet.Tokens);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBRifleBeginActionLocalControlPacket>)
            {
                Slot.Packet.Tokens.Append(Packet.Tokens);
            }
            // 网络消息按到达顺序追加. 同一条记录的所有字段必须使用相同下标.
            else if constexpr (std::is_same_v<TPacket, FBBBRifleFireRemoteMessagePacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBRifleReloadStartRemoteMessagePacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBRifleReloadEndRemoteMessagePacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
                Slot.Packet.Completed.Append(Packet.Completed);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBRifleFireAuthorityFactPacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBRifleReloadStartAuthorityFactPacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBRifleReloadEndAuthorityFactPacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
                Slot.Packet.Completed.Append(Packet.Completed);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBRifleVisibilityRemoteMessagePacket>)
            {
                Slot.Packet.Hidden.Append(Packet.Hidden);
                Slot.Packet.Revisions.Append(Packet.Revisions);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBRifleVisibilityAuthorityFactPacket>)
            {
                Slot.Packet.Hidden.Append(Packet.Hidden);
                Slot.Packet.Revisions.Append(Packet.Revisions);
            }
            else
            {
                // 只需要当前值的输入直接换成最新一份
                Slot.Packet = MoveTemp(Packet);
            }
        }
        Slot.bActive = true;
    }

private:
    //// Select 由参数类型匹配重载 并返回黑板中唯一对应的槽位

    static TBBBRifleInputSlot<FBBBRifleEndContactLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleEndContactLocalControlPacket &)
    {
        return State.EndContactLocalControl;
    }
    static TBBBRifleInputSlot<FBBBRifleEndActionLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleEndActionLocalControlPacket &)
    {
        return State.EndActionLocalControl;
    }
    static TBBBRifleInputSlot<FBBBRifleBeginContactLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleBeginContactLocalControlPacket &)
    {
        return State.BeginContactLocalControl;
    }
    static TBBBRifleInputSlot<FBBBRifleBeginActionLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleBeginActionLocalControlPacket &)
    {
        return State.BeginActionLocalControl;
    }
    static TBBBRifleInputSlot<FBBBRifleEquipLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleEquipLocalControlPacket &)
    {
        return State.Equip;
    }

    static TBBBRifleInputSlot<FBBBRifleEquipAuthorityFactPacket> &Select(FBBBRifleInputState &State, const FBBBRifleEquipAuthorityFactPacket &)
    {
        return State.AuthorityEquip;
    }

    static TBBBRifleInputSlot<FBBBRiflePrimaryLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRiflePrimaryLocalControlPacket &)
    {
        return State.Fire;
    }

    static TBBBRifleInputSlot<FBBBRifleSecondaryLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleSecondaryLocalControlPacket &)
    {
        return State.Reload;
    }

    static TBBBRifleInputSlot<FBBBRifleBlockFireLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleBlockFireLocalControlPacket &)
    {
        return State.BlockFire;
    }

    static TBBBRifleInputSlot<FBBBRifleAllowFireLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleAllowFireLocalControlPacket &)
    {
        return State.AllowFire;
    }

    static TBBBRifleInputSlot<FBBBRifleLoadAmmoLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleLoadAmmoLocalControlPacket &)
    {
        return State.LoadMagazine;
    }

    static TBBBRifleInputSlot<FBBBRifleInterruptReloadLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleInterruptReloadLocalControlPacket &)
    {
        return State.InterruptReload;
    }

    static TBBBRifleInputSlot<FBBBRifleFireRemoteMessagePacket> &Select(FBBBRifleInputState &State, const FBBBRifleFireRemoteMessagePacket &)
    {
        return State.RemoteFire;
    }

    static TBBBRifleInputSlot<FBBBRifleReloadStartRemoteMessagePacket> &Select(FBBBRifleInputState &State, const FBBBRifleReloadStartRemoteMessagePacket &)
    {
        return State.RemoteReloadStart;
    }

    static TBBBRifleInputSlot<FBBBRifleReloadEndRemoteMessagePacket> &Select(FBBBRifleInputState &State, const FBBBRifleReloadEndRemoteMessagePacket &)
    {
        return State.RemoteReloadEnd;
    }

    static TBBBRifleInputSlot<FBBBRifleFireAuthorityFactPacket> &Select(FBBBRifleInputState &State, const FBBBRifleFireAuthorityFactPacket &)
    {
        return State.AuthorityFire;
    }

    static TBBBRifleInputSlot<FBBBRifleReloadStartAuthorityFactPacket> &Select(FBBBRifleInputState &State, const FBBBRifleReloadStartAuthorityFactPacket &)
    {
        return State.AuthorityReloadStart;
    }

    static TBBBRifleInputSlot<FBBBRifleReloadEndAuthorityFactPacket> &Select(FBBBRifleInputState &State, const FBBBRifleReloadEndAuthorityFactPacket &)
    {
        return State.AuthorityReloadEnd;
    }

    static TBBBRifleInputSlot<FBBBRifleHideLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleHideLocalControlPacket &)
    {
        return State.HideLocalControl;
    }
    static TBBBRifleInputSlot<FBBBRifleShowLocalControlPacket> &Select(FBBBRifleInputState &State, const FBBBRifleShowLocalControlPacket &)
    {
        return State.ShowLocalControl;
    }
    static TBBBRifleInputSlot<FBBBRifleVisibilityRemoteMessagePacket> &Select(FBBBRifleInputState &State, const FBBBRifleVisibilityRemoteMessagePacket &)
    {
        return State.VisibilityRemoteMessage;
    }
    static TBBBRifleInputSlot<FBBBRifleVisibilityAuthorityFactPacket> &Select(FBBBRifleInputState &State, const FBBBRifleVisibilityAuthorityFactPacket &)
    {
        return State.VisibilityAuthorityFact;
    }
};
