#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ActionSystem/DomainData/States/BBBMeleeActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentEndActionLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ActionSystem/DomainData/States/BBBMeleeActionInputState.h"

/** 近战EndAction通知输入 */
struct FBBBMeleeEndActionLocalControlPacket final : public FBBBEquipmentEndActionLocalControlPacket<FBBBMeleeEndActionLocalControlPacket>
{
    /** 与公共包共用同一合并规则. 解析时已合并的输入直接赋值. */
    void Accumulate(const FBBBMeleeEndActionLocalControlPacket &Other)
    {
        FBBBEquipmentEndActionLocalControlPacket<FBBBMeleeEndActionLocalControlPacket>::Accumulate(Other);
    }

    /** @return 通知实例标识有效 */
    bool IsValid() const
    {
        return !Tokens.IsEmpty() && !Tokens.ContainsByPredicate([](int32 Value)
        {
            return Value < 0;
        });
    }

    /** @return 可以写入当前动作请求 */
    bool CanApply(const FBBBMeleeActionState &State) const
    {
        return true;
    }

    /** @param State	近战动作输入 @return 无 */
    void Apply(FBBBMeleeActionInputState &State) const
    {
        State.EndActions.Append(Tokens);
    }
};
