#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ActionSystem/DomainData/States/BBBRevolverActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentBlockFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ActionSystem/DomainData/States/BBBRevolverActionInputState.h"

/** 动画进入限制区间 请求暂时禁止开火 */
struct FBBBRevolverBlockFireLocalControlPacket final : public FBBBEquipmentBlockFireLocalControlPacket<FBBBRevolverBlockFireLocalControlPacket>
{
    /** @return 请求有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 可以写入本帧请求 */
    bool CanApply(const FBBBRevolverActionState &State) const
    {
        return !State.bHide;
    }

    /** @param State	左轮动作输入 @return 无 */
    void Apply(FBBBRevolverActionInputState &State) const
    {
        State.bBlockFireRequested = true;
    }
};
