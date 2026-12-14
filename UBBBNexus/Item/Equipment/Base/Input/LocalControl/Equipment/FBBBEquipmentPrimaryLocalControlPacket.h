#pragma once
#include "CoreMinimal.h"

struct FBBBEquipmentInputState;


/** 公共输入在提交时合并 具体实例在解析时检查并应用 */
template<typename TDerived = void>
struct FBBBEquipmentPrimaryLocalControlPacket
{
    /** 本次主行为中独立按下的次数 持续按住时为零 */
    int32 PressCount = 1;

    void Accumulate(const FBBBEquipmentPrimaryLocalControlPacket &Packet)
    {
        PressCount += Packet.PressCount;
    }

    /** 只检查公共字段的格式. 实例的许可由具体包判断. */
    bool IsValid() const
    {
        return PressCount >= 0;
    }

    /** 公共包不能直接写入实例的动作状态. */
    bool CanApply(const FBBBEquipmentInputState &) const
    {
        return false;
    }

    /** 由具体包的 Apply 写入黑板. 公共包不重复写入. */
    void Apply(FBBBEquipmentInputState &) const
    {
    }
};
