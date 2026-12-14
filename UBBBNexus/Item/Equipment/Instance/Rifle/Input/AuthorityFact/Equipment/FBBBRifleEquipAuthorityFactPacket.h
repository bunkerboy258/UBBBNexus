#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/AuthorityFact/Equipment/FBBBEquipmentEquipAuthorityFactPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionInputState.h"

/** 镜像登记本轮挂接事件. 仅提交表现所需的请求 不重建持有关系. */
struct FBBBRifleEquipAuthorityFactPacket final : public FBBBEquipmentEquipAuthorityFactPacket<FBBBRifleEquipAuthorityFactPacket>
{
    /** 无字段请求由槽位的激活标记表示. */
    void Accumulate(const FBBBRifleEquipAuthorityFactPacket &)
    {
    }

    /** @return 输入数据有效 */
    bool IsValid() const
    {
        return true;
    }

    /**
     * @param State	当前动作状态
     * @return 输入可写入本帧状态
     */
    bool CanApply(const FBBBRifleActionState &State) const
    {
        return true;
    }

    /**
     * @param State	本类装备的动作输入状态
     * @return 无
     */
    void Apply(FBBBRifleActionInputState &State) const
    {
        State.bEquipRequested = true;
    }
};
