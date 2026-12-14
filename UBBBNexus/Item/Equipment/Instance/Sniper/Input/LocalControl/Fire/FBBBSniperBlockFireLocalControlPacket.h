#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/DomainData/States/BBBSniperActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentBlockFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/DomainData/States/BBBSniperActionInputState.h"

/** 动画进入限制区间 请求暂时禁止开火 */
struct FBBBSniperBlockFireLocalControlPacket final : public FBBBEquipmentBlockFireLocalControlPacket<FBBBSniperBlockFireLocalControlPacket>
{
    /** @return 请求有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 可以写入本帧请求 */
    bool CanApply(const FBBBSniperActionState &State) const
    {
        return !State.bHide;
    }

    /** @param State	狙击枪动作输入 @return 无 */
    void Apply(FBBBSniperActionInputState &State) const
    {
        State.bBlockFireRequested = true;
    }
};
