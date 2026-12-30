#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"

/** 权威端下发的换弹结束事件. 同一下标的序号和完成标记属于同一次动作. */
struct FBBBRifleReloadEndAuthorityFactPacket final
{
    /** 本帧收到的动作序号 */
    TArray<int32> Sequences;

    /** 这次持有期间的消息版本 相同下标对应同一条动作记录 */
    TArray<uint64> Revisions;

    /** 是否自然装填完成 */
    TArray<bool> Completed;

    /** @return 字段数量和动作序号有效 */
    bool IsValid() const
    {
        return !Sequences.IsEmpty() && Sequences.Num() == Revisions.Num() && Completed.Num() == Sequences.Num()
            && !Sequences.ContainsByPredicate([](int32 Value)
            {
                return Value < 0;
            })
            && !Revisions.Contains(uint64(0));
    }

    /**
     * @param State	本类装备当前动作事实
     * @return 是否有更新的结果
     */
    bool CanApply(const FBBBRifleActionState &State) const
    {
        return Revisions.ContainsByPredicate([&State](uint64 Value)
        {
            return Value > State.ActionRevision;
        });
    }

    /**
     * @param State	本类装备的动作事实
     * @return 无
     */
    void Apply(FBBBRifleActionState &State) const
    {
        for (int32 Index = 0; Index < Sequences.Num(); ++Index)
        {
            // 同一批里也可能混有旧消息 逐条和最新应用的版本比较
            if (Revisions[Index] <= State.ActionRevision)
            {
                continue;
            }

            State.ActionRevision = Revisions[Index];
            State.ReloadSequence = Sequences[Index];
            State.bIsReloading = false;
            State.bMagazineInserted = Completed[Index];
            State.bReloadCompletedThisFrame = Completed[Index];
        }
    }

    void Accumulate(const FBBBRifleReloadEndAuthorityFactPacket &Packet)
    {
        Sequences.Append(Packet.Sequences);
        Revisions.Append(Packet.Revisions);
        Completed.Append(Packet.Completed);
    }
};
