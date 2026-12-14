#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/DomainData/States/BBBSniperActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentAllowFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/DomainData/States/BBBSniperActionInputState.h"

/** 动画允许恢复输入 只解除动画带来的限制 */
struct FBBBSniperAllowFireLocalControlPacket final : public FBBBEquipmentAllowFireLocalControlPacket<FBBBSniperAllowFireLocalControlPacket>
{
    /** @return 请求有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 可以写入本帧请求 */
    bool CanApply(const FBBBSniperActionState &State) const
    {
        return true;
    }

    /** @param State	狙击枪动作输入 @return 无 */
    void Apply(FBBBSniperActionInputState &State) const
    {
        State.bAllowFireRequested = true;
    }
};
