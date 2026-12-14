#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentBlockFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionInputState.h"

/** 网格可见时接收动画区间的限制通知. 仅登记本轮请求 */
struct FBBBRifleBlockFireLocalControlPacket final : public FBBBEquipmentBlockFireLocalControlPacket<FBBBRifleBlockFireLocalControlPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBRifleBlockFireLocalControlPacket &)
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
        return !State.bHide;
    }

    /**
     * @param State	步枪动作输入
     * @return 无
     */
    void Apply(FBBBRifleActionInputState &State) const
    {
        State.bBlockFireRequested = true;
    }
};
