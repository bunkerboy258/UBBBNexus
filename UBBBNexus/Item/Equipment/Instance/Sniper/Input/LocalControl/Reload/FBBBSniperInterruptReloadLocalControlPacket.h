#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/DomainData/States/BBBSniperActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Reload/FBBBEquipmentInterruptReloadLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/DomainData/States/BBBSniperActionInputState.h"

/** 收到换弹结束通知 动作是否正常完成还要看本轮的装入结果 */
struct FBBBSniperInterruptReloadLocalControlPacket final : public FBBBEquipmentInterruptReloadLocalControlPacket<FBBBSniperInterruptReloadLocalControlPacket>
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
        State.bInterruptReloadRequested = true;
    }
};
