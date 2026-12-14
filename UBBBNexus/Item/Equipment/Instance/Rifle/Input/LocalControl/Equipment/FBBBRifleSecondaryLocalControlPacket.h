#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentSecondaryLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionInputState.h"

/** 将公共次要操作映射为本轮换弹请求. 后续由动作系统判断状态变化 */
struct FBBBRifleSecondaryLocalControlPacket final : public FBBBEquipmentSecondaryLocalControlPacket<FBBBRifleSecondaryLocalControlPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBRifleSecondaryLocalControlPacket &)
    {
    }

    /** @return 输入数据有效 */
    bool IsValid() const
    {
        return true;
    }

    /**
     * @param State	当前动作状态
     * @return 输入可写入本帧状态
     */
    bool CanApply(const FBBBRifleActionState &State) const
    {
        return !State.bHide;
    }

    /**
     * @param State	本类装备的动作输入状态
     * @return 无
     */
    void Apply(FBBBRifleActionInputState &State) const
    {
        State.bReloadRequested = true;
    }
};
