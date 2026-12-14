#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionState.h"

/** 网格显示请求 不改变玩法动作 */
struct FBBBMinigunShowLocalControlPacket final : public FBBBEquipmentShowLocalControlPacket<FBBBMinigunShowLocalControlPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBMinigunShowLocalControlPacket &)
    {
    }

    /** @return 请求格式有效 */
    bool IsValid() const { return true; }
    /** @param State 当前事实 @return 允许设置网格状态 */
    bool CanApply(const FBBBMinigunActionState &State) const { return true; }
    /** @param State 本装备网格状态 @return 无 */
    void Apply(FBBBMinigunActionState &State) const { State.bHide = false; }
};
