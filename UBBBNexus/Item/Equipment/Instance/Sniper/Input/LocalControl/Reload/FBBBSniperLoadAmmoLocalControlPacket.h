#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/DomainData/States/BBBSniperActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Reload/FBBBEquipmentLoadAmmoLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/DomainData/States/BBBSniperActionInputState.h"

/** 动画到达装入帧 先记下通知 等动作处理器统一更新 */
struct FBBBSniperLoadAmmoLocalControlPacket final : public FBBBEquipmentLoadAmmoLocalControlPacket<FBBBSniperLoadAmmoLocalControlPacket>
{
    /** @return 输入数据是否有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 输入是否可写入本帧状态 */
    bool CanApply(const FBBBSniperActionState &State) const
    {
        return true;
    }

    /**
     * 将请求写入动作领域状态
     * @param State	狙击枪动作输入状态
     * @return 无
     */
    void Apply(FBBBSniperActionInputState &State) const
    {
        State.bLoadMagazineRequested = true;
    }
};
