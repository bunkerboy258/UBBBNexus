#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentHideLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"

/** 只更新网格隐藏标记. 后续主动请求可据此判断能否接受 */
struct FBBBRifleHideLocalControlPacket final : public FBBBEquipmentHideLocalControlPacket<FBBBRifleHideLocalControlPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBRifleHideLocalControlPacket &)
    {
    }

    /** @return 请求格式有效 */
    bool IsValid() const
    {
        return true;
    }

    /**
     * @param State	当前事实
     * @return 允许设置网格状态
     */
    bool CanApply(const FBBBRifleActionState &State) const
    {
        return true;
    }

    /**
     * @param State	本装备网格状态
     * @return 无
     */
    void Apply(FBBBRifleActionState &State) const
    {
        State.bHide = true;
    }
};
