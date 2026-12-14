#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentAllowFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionInputState.h"

/** 记录动画区间的解除限制通知. 实际状态由动作处理器统一更新 */
struct FBBBRifleAllowFireLocalControlPacket final : public FBBBEquipmentAllowFireLocalControlPacket<FBBBRifleAllowFireLocalControlPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBRifleAllowFireLocalControlPacket &)
    {
    }

    /** @return 请求有效 */
    bool IsValid() const
    {
        return true;
    }

    /**
     * @param State	当前动作状态
     * @return 可以写入本帧请求
     */
    bool CanApply(const FBBBRifleActionState &State) const
    {
        return true;
    }

    /**
     * @param State	步枪动作输入
     * @return 无
     */
    void Apply(FBBBRifleActionInputState &State) const
    {
        State.bAllowFireRequested = true;
    }
};
