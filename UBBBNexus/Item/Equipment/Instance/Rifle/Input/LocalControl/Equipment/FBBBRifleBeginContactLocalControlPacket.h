#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentBeginContactLocalControlPacket.h"

/** 接触开始通知来自公共接口. 本实例不消费该事件 因此 CanApply 始终拒绝. */
struct FBBBRifleBeginContactLocalControlPacket final : public FBBBEquipmentBeginContactLocalControlPacket<FBBBRifleBeginContactLocalControlPacket>
{
    /** @return 请求格式有效 */
    bool IsValid() const
    {
        return true;
    }

    /**
     * @param State	当前动作状态
     * @return 本类不支持此操作
     */
    bool CanApply(const FBBBRifleActionState &State) const
    {
        return false;
    }

    /**
     * @param State	不修改的本类状态
     * @return 无
     */
    template<typename TState>
    void Apply(TState &State) const
    {
    }
};
