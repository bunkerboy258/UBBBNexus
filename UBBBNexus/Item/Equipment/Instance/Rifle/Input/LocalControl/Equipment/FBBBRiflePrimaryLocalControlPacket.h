#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentPrimaryLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionInputState.h"

/** 网格可见时登记主动作请求. 解析阶段只记录请求 是否执行由动作处理器决定 */
struct FBBBRiflePrimaryLocalControlPacket final : public FBBBEquipmentPrimaryLocalControlPacket<FBBBRiflePrimaryLocalControlPacket>
{
    /** @return 输入数据有效 */
    bool IsValid() const
    {
        return PressCount >= 0;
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
        State.bPrimaryRequested = true;
        State.PrimaryPressCount += PressCount;
    }
};
