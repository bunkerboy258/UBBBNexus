#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentBeginContactLocalControlPacket.h"

/** 接触开始属于公共接口 这类装备忽略该通知 */
struct FBBBMinigunBeginContactLocalControlPacket final : public FBBBEquipmentBeginContactLocalControlPacket<FBBBMinigunBeginContactLocalControlPacket>
{
    /** 与公共包共用同一合并规则. 解析时已合并的输入直接赋值. */
    void Accumulate(const FBBBMinigunBeginContactLocalControlPacket &Other)
    {
        FBBBEquipmentBeginContactLocalControlPacket<FBBBMinigunBeginContactLocalControlPacket>::Accumulate(Other);
    }

    /** @return 请求格式有效 */
    bool IsValid() const
    {
        return true;
    }
    /** @return 本类不支持此操作 */
    bool CanApply(const FBBBMinigunActionState &State) const
    {
        return false;
    }
    /** @param State 不修改的本类状态 @return 无 */
    template<typename TState>
    void Apply(TState &State) const
    {
    }
};
