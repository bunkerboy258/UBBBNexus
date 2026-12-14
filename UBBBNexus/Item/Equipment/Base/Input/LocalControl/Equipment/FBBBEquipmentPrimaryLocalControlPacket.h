#pragma once
#include "CoreMinimal.h"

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
};
