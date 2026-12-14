#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentAllowFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionInputState.h"

/** 动画允许恢复输入 只解除动画带来的限制 */
struct FBBBMinigunAllowFireLocalControlPacket final : public FBBBEquipmentAllowFireLocalControlPacket<FBBBMinigunAllowFireLocalControlPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBMinigunAllowFireLocalControlPacket &)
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
        return true;
    }

    /** @param State	转管机枪动作输入 @return 无 */
    void Apply(FBBBMinigunActionInputState &State) const
    {
        State.bAllowFireRequested = true;
    }
};
