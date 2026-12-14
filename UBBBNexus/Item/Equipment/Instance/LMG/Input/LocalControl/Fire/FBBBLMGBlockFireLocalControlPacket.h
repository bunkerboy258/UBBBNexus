#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/ActionSystem/DomainData/States/BBBLMGActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentBlockFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/ActionSystem/DomainData/States/BBBLMGActionInputState.h"

/** 动画进入限制区间 请求暂时禁止开火 */
struct FBBBLMGBlockFireLocalControlPacket final : public FBBBEquipmentBlockFireLocalControlPacket<FBBBLMGBlockFireLocalControlPacket>
{
    /** @return 请求有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 可以写入本帧请求 */
    bool CanApply(const FBBBLMGActionState &State) const
    {
        return !State.bHide;
    }

    /** @param State	轻机枪动作输入 @return 无 */
    void Apply(FBBBLMGActionInputState &State) const
    {
        State.bBlockFireRequested = true;
    }
};
