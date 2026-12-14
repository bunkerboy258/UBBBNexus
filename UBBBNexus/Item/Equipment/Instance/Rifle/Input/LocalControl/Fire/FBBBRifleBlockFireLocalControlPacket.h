#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentBlockFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionInputState.h"

/** 动画进入限制区间 请求暂时禁止开火 */
struct FBBBRifleBlockFireLocalControlPacket final : public FBBBEquipmentBlockFireLocalControlPacket<FBBBRifleBlockFireLocalControlPacket>
{
    /** @return 请求有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 可以写入本帧请求 */
    bool CanApply(const FBBBRifleActionState &State) const
    {
        return !State.bHide;
    }

    /** @param State	步枪动作输入 @return 无 */
    void Apply(FBBBRifleActionInputState &State) const
    {
        State.bBlockFireRequested = true;
    }
};
