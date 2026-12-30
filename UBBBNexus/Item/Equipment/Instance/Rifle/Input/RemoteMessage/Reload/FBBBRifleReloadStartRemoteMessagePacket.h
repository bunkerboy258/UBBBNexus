#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"

/** 控制端上报的换弹开始事件. 序号标识动作 版本号决定记录能否覆盖当前状态. */
struct FBBBRifleReloadStartRemoteMessagePacket final
{
    /** 本帧收到的动作序号 */
    TArray<int32> Sequences;

    /** 这次持有期间的消息版本 相同下标对应同一条动作记录 */
    TArray<uint64> Revisions;
    /** 动作开始时的姿势 */
    TArray<uint8> Poses;
    /** 动作开始时刻 */
    TArray<double> Times;
    /** 插匣是否生效 */
    TArray<bool> Inserted;

    /** @return 字段数量和动作序号有效 */
    bool IsValid() const
    {
        return !Sequences.IsEmpty() && Sequences.Num() == Revisions.Num()
            && Poses.Num() == Sequences.Num() && Times.Num() == Sequences.Num() && Inserted.Num() == Sequences.Num()
            && !Times.ContainsByPredicate([](double Value) { return !FMath::IsFinite(Value); })
            && !Poses.ContainsByPredicate([](uint8 Value) { return Value >= 4; })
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
            State.bIsReloading = true;
            State.ReloadPose = Poses[Index];
            State.ReloadStartTime = Times[Index];
            State.bMagazineInserted = Inserted[Index];
            State.bReloadCompletedThisFrame = false;
        }
    }

    void Accumulate(const FBBBRifleReloadStartRemoteMessagePacket &Packet)
    {
        Sequences.Append(Packet.Sequences);
        Revisions.Append(Packet.Revisions);
        Poses.Append(Packet.Poses);
        Times.Append(Packet.Times);
        Inserted.Append(Packet.Inserted);
    }
};
