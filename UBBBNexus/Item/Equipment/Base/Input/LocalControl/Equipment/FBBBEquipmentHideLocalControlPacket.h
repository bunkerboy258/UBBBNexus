#pragma once
#include "CoreMinimal.h"

struct FBBBEquipmentInputState;

/** 装备网格隐藏输入契约 */
template<typename TDerived = void>
struct FBBBEquipmentHideLocalControlPacket
{

    void Accumulate(const FBBBEquipmentHideLocalControlPacket &)
    {
    }

    /** 只检查公共字段的格式. 实例的许可由具体包判断. */
    bool IsValid() const
    {
        return true;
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
