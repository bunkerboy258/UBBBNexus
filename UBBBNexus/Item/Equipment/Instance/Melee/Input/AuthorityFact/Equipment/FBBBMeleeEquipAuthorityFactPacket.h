#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ActionSystem/DomainData/States/BBBMeleeActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/AuthorityFact/Equipment/FBBBEquipmentEquipAuthorityFactPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ActionSystem/DomainData/States/BBBMeleeActionInputState.h"

/** 让镜像准备本次装备的动画表现 */
struct FBBBMeleeEquipAuthorityFactPacket final : public FBBBEquipmentEquipAuthorityFactPacket<FBBBMeleeEquipAuthorityFactPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBMeleeEquipAuthorityFactPacket &)
    {
    }

    /** @return 输入数据有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 输入可写入本帧状态 */
    bool CanApply(const FBBBMeleeActionState &State) const
    {
        return true;
    }

    /** @param State	本类装备的动作输入状态 @return 无 */
    void Apply(FBBBMeleeActionInputState &State) const
    {
        State.bEquip = true;
    }
};
