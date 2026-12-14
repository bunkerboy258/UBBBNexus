#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Reload/FBBBEquipmentLoadAmmoLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionInputState.h"

/** 动画到达装入帧 先记下通知 等动作处理器统一更新 */
struct FBBBMinigunLoadAmmoLocalControlPacket final : public FBBBEquipmentLoadAmmoLocalControlPacket<FBBBMinigunLoadAmmoLocalControlPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBMinigunLoadAmmoLocalControlPacket &)
    {
    }

    /** @return 输入数据是否有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 输入是否可写入本帧状态 */
    bool CanApply(const FBBBMinigunActionState &State) const
    {
        return true;
    }

    /**
     * 将请求写入动作领域状态
     * @param State	转管机枪动作输入状态
     * @return 无
     */
    void Apply(FBBBMinigunActionInputState &State) const
    {
        State.bLoadMagazineRequested = true;
    }
};
