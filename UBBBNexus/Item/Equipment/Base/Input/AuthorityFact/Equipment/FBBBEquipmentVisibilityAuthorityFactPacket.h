#pragma once
#include "CoreMinimal.h"
/** 当前网格隐藏结果的公共契约 */
template<typename TDerived = void>
struct FBBBEquipmentVisibilityAuthorityFactPacket
{
    /** 已成立的网格隐藏结果 */
    TArray<bool> Hidden;
    /** 对应结果版本 */
    TArray<uint64> Revisions;

    void Accumulate(const FBBBEquipmentVisibilityAuthorityFactPacket &Packet)
    {
        Hidden.Append(Packet.Hidden);
        Revisions.Append(Packet.Revisions);
    }
};
