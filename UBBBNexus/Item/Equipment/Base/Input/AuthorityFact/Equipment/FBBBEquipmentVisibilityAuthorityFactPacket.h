#pragma once
#include "CoreMinimal.h"

struct FBBBEquipmentInputState;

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

    /** 只检查公共字段的格式. 实例的许可由具体包判断. */
    bool IsValid() const
    {
        return !Hidden.IsEmpty() && Hidden.Num() == Revisions.Num() && !Revisions.Contains(uint64(0));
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
