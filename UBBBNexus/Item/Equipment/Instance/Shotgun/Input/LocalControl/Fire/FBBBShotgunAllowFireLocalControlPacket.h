#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ActionSystem/DomainData/States/BBBShotgunActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentAllowFireLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ActionSystem/DomainData/States/BBBShotgunActionInputState.h"

/** 动画允许恢复输入 只解除动画带来的限制 */
struct FBBBShotgunAllowFireLocalControlPacket final : public FBBBEquipmentAllowFireLocalControlPacket<FBBBShotgunAllowFireLocalControlPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBShotgunAllowFireLocalControlPacket &)
    {
    }

    /** @return 请求有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 可以写入本帧请求 */
    bool CanApply(const FBBBShotgunActionState &State) const
    {
        return true;
    }

    /** @param State	霰弹枪动作输入 @return 无 */
    void Apply(FBBBShotgunActionInputState &State) const
    {
        State.bAllowFireRequested = true;
    }
};
