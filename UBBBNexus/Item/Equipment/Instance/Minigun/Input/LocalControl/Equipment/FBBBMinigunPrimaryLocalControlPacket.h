#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentPrimaryLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionInputState.h"

/** 记录主动作请求 具体能否执行留给动作处理器判断 */
struct FBBBMinigunPrimaryLocalControlPacket final : public FBBBEquipmentPrimaryLocalControlPacket<FBBBMinigunPrimaryLocalControlPacket>
{
    /** 与公共包共用同一合并规则. 解析时已合并的输入直接赋值. */
    void Accumulate(const FBBBMinigunPrimaryLocalControlPacket &Other)
    {
        FBBBEquipmentPrimaryLocalControlPacket<FBBBMinigunPrimaryLocalControlPacket>::Accumulate(Other);
    }

    /** @return 输入数据有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @return 输入可写入本帧状态 */
    bool CanApply(const FBBBMinigunActionState &State) const
    {
        return !State.bHide;
    }

    /** @param State	本类装备的动作输入状态 @return 无 */
    void Apply(FBBBMinigunActionInputState &State) const
    {
        State.bPrimaryRequested = true;
    }
};
