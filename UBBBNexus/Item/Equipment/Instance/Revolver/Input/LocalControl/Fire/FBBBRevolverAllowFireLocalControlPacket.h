#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ActionSystem/DomainData/States/BBBRevolverActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentAllowFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ActionSystem/DomainData/States/BBBRevolverActionInputState.h"

/** 动画允许恢复输入 只解除动画带来的限制 */
struct FBBBRevolverAllowFireLocalControlPacket final : public FBBBEquipmentAllowFireLocalControlPacket<FBBBRevolverAllowFireLocalControlPacket>
{
    /** @return 请求有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 可以写入本帧请求 */
    bool CanApply(const FBBBRevolverActionState &State) const
    {
        return true;
    }

    /** @param State	左轮动作输入 @return 无 */
    void Apply(FBBBRevolverActionInputState &State) const
    {
        State.bAllowFireRequested = true;
    }
};
