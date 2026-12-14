#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/ActionSystem/DomainData/States/BBBPistolActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentBlockFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/ActionSystem/DomainData/States/BBBPistolActionInputState.h"

/** 动画进入限制区间 请求暂时禁止开火 */
struct FBBBPistolBlockFireLocalControlPacket final : public FBBBEquipmentBlockFireLocalControlPacket<FBBBPistolBlockFireLocalControlPacket>
{
    /** @return 请求有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 可以写入本帧请求 */
    bool CanApply(const FBBBPistolActionState &State) const
    {
        return !State.bHide;
    }

    /** @param State	手枪动作输入 @return 无 */
    void Apply(FBBBPistolActionInputState &State) const
    {
        State.bBlockFireRequested = true;
    }
};
