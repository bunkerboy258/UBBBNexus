#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"

/** 权威端下发的动作序号. 依据 FireRevision 跳过已处理的记录. */
struct FBBBRifleFireAuthorityFactPacket final
{
    /** 本帧收到的动作序号 */
    TArray<int32> Sequences;

    /** 这次持有期间的消息版本 相同下标对应同一条动作记录 */
    TArray<uint64> Revisions;
    /** 发射时精瞄状态 */
    TArray<bool> Aimed;
    /** 各次实际发射的动作时钟 */
    TArray<double> Times;

    /** @return 字段数量和动作序号有效 */
    bool IsValid() const
    {
        return !Sequences.IsEmpty() && Sequences.Num() == Revisions.Num()
            && Sequences.Num() == Aimed.Num() && Times.Num() == Sequences.Num()
            && !Times.ContainsByPredicate([](double Value) { return !FMath::IsFinite(Value); })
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
            return Value > State.FireRevision;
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
            if (Revisions[Index] <= State.FireRevision)
            {
                continue;
            }

            State.FireRevision = Revisions[Index];
            State.FireSequence = Sequences[Index];
            State.bAimedShot = Aimed[Index];
            State.ShotTime = Times[Index];
        }
    }

    void Accumulate(const FBBBRifleFireAuthorityFactPacket &Packet)
    {
        Sequences.Append(Packet.Sequences);
        Revisions.Append(Packet.Revisions);
        Aimed.Append(Packet.Aimed);
        Times.Append(Packet.Times);
    }
};
