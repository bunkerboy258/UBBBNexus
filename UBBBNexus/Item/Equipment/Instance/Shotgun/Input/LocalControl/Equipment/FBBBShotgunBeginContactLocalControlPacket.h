#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ActionSystem/DomainData/States/BBBShotgunActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentBeginContactLocalControlPacket.h"

/** 接触开始属于公共接口 这类装备忽略该通知 */
struct FBBBShotgunBeginContactLocalControlPacket final : public FBBBEquipmentBeginContactLocalControlPacket<FBBBShotgunBeginContactLocalControlPacket>
{
    /** 与公共包共用同一合并规则. 解析时已合并的输入直接赋值. */
    void Accumulate(const FBBBShotgunBeginContactLocalControlPacket &Other)
    {
        FBBBEquipmentBeginContactLocalControlPacket<FBBBShotgunBeginContactLocalControlPacket>::Accumulate(Other);
    }

    /** @return 请求格式有效 */
    bool IsValid() const
    {
        return true;
    }
    /** @return 本类不支持此操作 */
    bool CanApply(const FBBBShotgunActionState &State) const
    {
        return false;
    }
    /** @param State 不修改的本类状态 @return 无 */
    template<typename TState>
    void Apply(TState &State) const
    {
    }
};
