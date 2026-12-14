#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ActionSystem/DomainData/States/BBBShotgunActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Reload/FBBBEquipmentLoadAmmoLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ActionSystem/DomainData/States/BBBShotgunActionInputState.h"

/** 霰弹枪装入弹药输入 */
struct FBBBShotgunLoadAmmoLocalControlPacket final : public FBBBEquipmentLoadAmmoLocalControlPacket<FBBBShotgunLoadAmmoLocalControlPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBShotgunLoadAmmoLocalControlPacket &)
    {
    }

    /** @return 输入数据是否有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 输入是否可写入本帧状态 */
    bool CanApply(const FBBBShotgunActionState &State) const
    {
        return true;
    }

    /**
     * 将请求写入动作领域状态
     * @param State	霰弹枪动作输入状态
     * @return 无
     */
    void Apply(FBBBShotgunActionInputState &State) const
    {
        State.bLoadAmmoRequested = true;
    }
};
