#pragma once

#include <type_traits>

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/RuntimeData/BBBLMGRuntimeData.h"

struct FBBBLMGParseUpdateContext;

/** 提交时分类存放输入 更新时再按顺序检查和应用 */
class FBBBLMGParseProcessor final
{
public:
    /** @param Context	本轮装备数据和控制身份 @return 无 处理收到的输入 */
    static void Update(FBBBLMGParseUpdateContext &Context);

    /** @param Data	当前装备的运行数据 @return 无 清空等待解析的输入 */
    static void Clear(FBBBLMGRuntimeData &Data);

    /**
     * @param Data		接收输入的装备数据
     * @param Packet	本次提交的包
     * @return 无 按包的类型找到对应的输入槽
     */
    template<typename TPacket>
    static void Submit(FBBBLMGRuntimeData &Data, TPacket Packet)
    {
        // 包的类型决定用哪个槽 按键次数累加 动画通知按收到的顺序保留编号
        auto &Slot = Select(Data.Parse.InputState, Packet);
        if constexpr (std::is_same_v<TPacket, FBBBLMGPrimaryLocalControlPacket>)
        {
            if (!Slot.bActive)
            {
                Slot.Packet.PressCount = 0;
            }
            Slot.Packet.PressCount += Packet.PressCount;
        }
        if constexpr (!std::is_same_v<TPacket, FBBBLMGPrimaryLocalControlPacket>)
        {
            if constexpr (std::is_same_v<TPacket, FBBBLMGEndContactLocalControlPacket>)
            {
                Slot.Packet.Tokens.Append(Packet.Tokens);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBLMGEndActionLocalControlPacket>)
            {
                Slot.Packet.Tokens.Append(Packet.Tokens);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBLMGBeginContactLocalControlPacket>)
            {
                Slot.Packet.Tokens.Append(Packet.Tokens);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBLMGBeginActionLocalControlPacket>)
            {
                Slot.Packet.Tokens.Append(Packet.Tokens);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBLMGFireRemoteMessagePacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBLMGReloadStartRemoteMessagePacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBLMGReloadEndRemoteMessagePacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
                Slot.Packet.Completed.Append(Packet.Completed);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBLMGFireAuthorityFactPacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBLMGReloadStartAuthorityFactPacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBLMGReloadEndAuthorityFactPacket>)
            {
                Slot.Packet.Sequences.Append(Packet.Sequences);
                Slot.Packet.Revisions.Append(Packet.Revisions);
                Slot.Packet.Completed.Append(Packet.Completed);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBLMGVisibilityRemoteMessagePacket>)
            {
                Slot.Packet.Hidden.Append(Packet.Hidden);
                Slot.Packet.Revisions.Append(Packet.Revisions);
            }
            else if constexpr (std::is_same_v<TPacket, FBBBLMGVisibilityAuthorityFactPacket>)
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
    static TBBBLMGInputSlot<FBBBLMGEndContactLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGEndContactLocalControlPacket &)
    {
        return State.EndContactLocalControl;
    }
    static TBBBLMGInputSlot<FBBBLMGEndActionLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGEndActionLocalControlPacket &)
    {
        return State.EndActionLocalControl;
    }
    static TBBBLMGInputSlot<FBBBLMGBeginContactLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGBeginContactLocalControlPacket &)
    {
        return State.BeginContactLocalControl;
    }
    static TBBBLMGInputSlot<FBBBLMGBeginActionLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGBeginActionLocalControlPacket &)
    {
        return State.BeginActionLocalControl;
    }
    static TBBBLMGInputSlot<FBBBLMGEquipLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGEquipLocalControlPacket &)
    {
        return State.Equip;
    }

    static TBBBLMGInputSlot<FBBBLMGEquipAuthorityFactPacket> &Select(FBBBLMGInputState &State, const FBBBLMGEquipAuthorityFactPacket &)
    {
        return State.AuthorityEquip;
    }

    static TBBBLMGInputSlot<FBBBLMGPrimaryLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGPrimaryLocalControlPacket &)
    {
        return State.Fire;
    }

    static TBBBLMGInputSlot<FBBBLMGSecondaryLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGSecondaryLocalControlPacket &)
    {
        return State.Reload;
    }

    static TBBBLMGInputSlot<FBBBLMGBlockFireLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGBlockFireLocalControlPacket &)
    {
        return State.BlockFire;
    }

    static TBBBLMGInputSlot<FBBBLMGAllowFireLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGAllowFireLocalControlPacket &)
    {
        return State.AllowFire;
    }

    static TBBBLMGInputSlot<FBBBLMGLoadAmmoLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGLoadAmmoLocalControlPacket &)
    {
        return State.LoadMagazine;
    }

    static TBBBLMGInputSlot<FBBBLMGInterruptReloadLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGInterruptReloadLocalControlPacket &)
    {
        return State.InterruptReload;
    }



    static TBBBLMGInputSlot<FBBBLMGFireRemoteMessagePacket> &Select(FBBBLMGInputState &State, const FBBBLMGFireRemoteMessagePacket &)
    {
        return State.RemoteFire;
    }

    static TBBBLMGInputSlot<FBBBLMGReloadStartRemoteMessagePacket> &Select(FBBBLMGInputState &State, const FBBBLMGReloadStartRemoteMessagePacket &)
    {
        return State.RemoteReloadStart;
    }

    static TBBBLMGInputSlot<FBBBLMGReloadEndRemoteMessagePacket> &Select(FBBBLMGInputState &State, const FBBBLMGReloadEndRemoteMessagePacket &)
    {
        return State.RemoteReloadEnd;
    }

    static TBBBLMGInputSlot<FBBBLMGFireAuthorityFactPacket> &Select(FBBBLMGInputState &State, const FBBBLMGFireAuthorityFactPacket &)
    {
        return State.AuthorityFire;
    }

    static TBBBLMGInputSlot<FBBBLMGReloadStartAuthorityFactPacket> &Select(FBBBLMGInputState &State, const FBBBLMGReloadStartAuthorityFactPacket &)
    {
        return State.AuthorityReloadStart;
    }

    static TBBBLMGInputSlot<FBBBLMGReloadEndAuthorityFactPacket> &Select(FBBBLMGInputState &State, const FBBBLMGReloadEndAuthorityFactPacket &)
    {
        return State.AuthorityReloadEnd;
    }

    static TBBBLMGInputSlot<FBBBLMGHideLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGHideLocalControlPacket &)
    {
        return State.HideLocalControl;
    }
    static TBBBLMGInputSlot<FBBBLMGShowLocalControlPacket> &Select(FBBBLMGInputState &State, const FBBBLMGShowLocalControlPacket &)
    {
        return State.ShowLocalControl;
    }
    static TBBBLMGInputSlot<FBBBLMGVisibilityRemoteMessagePacket> &Select(FBBBLMGInputState &State, const FBBBLMGVisibilityRemoteMessagePacket &)
    {
        return State.VisibilityRemoteMessage;
    }
    static TBBBLMGInputSlot<FBBBLMGVisibilityAuthorityFactPacket> &Select(FBBBLMGInputState &State, const FBBBLMGVisibilityAuthorityFactPacket &)
    {
        return State.VisibilityAuthorityFact;
    }
};
