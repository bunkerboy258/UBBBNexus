#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentBlockFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionInputState.h"

/** 动画进入限制区间 请求暂时禁止开火 */
struct FBBBMinigunBlockFireLocalControlPacket final : public FBBBEquipmentBlockFireLocalControlPacket<FBBBMinigunBlockFireLocalControlPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBMinigunBlockFireLocalControlPacket &)
    {
    }

    /** @return 请求有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 可以写入本帧请求 */
    bool CanApply(const FBBBMinigunActionState &State) const
    {
        return !State.bHide;
    }

    /** @param State	转管机枪动作输入 @return 无 */
    void Apply(FBBBMinigunActionInputState &State) const
    {
        State.bBlockFireRequested = true;
    }
};
