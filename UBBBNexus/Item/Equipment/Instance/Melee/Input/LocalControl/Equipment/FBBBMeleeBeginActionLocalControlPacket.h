#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ActionSystem/DomainData/States/BBBMeleeActionState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentBeginActionLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ActionSystem/DomainData/States/BBBMeleeActionInputState.h"

/** 近战BeginAction通知输入 */
struct FBBBMeleeBeginActionLocalControlPacket final : public FBBBEquipmentBeginActionLocalControlPacket<FBBBMeleeBeginActionLocalControlPacket>
{
    /** 与公共包共用同一合并规则. 解析时已合并的输入直接赋值. */
    void Accumulate(const FBBBMeleeBeginActionLocalControlPacket &Other)
    {
        FBBBEquipmentBeginActionLocalControlPacket<FBBBMeleeBeginActionLocalControlPacket>::Accumulate(Other);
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
        return !State.bHide;
    }

    /** @param State	近战动作输入 @return 无 */
    void Apply(FBBBMeleeActionInputState &State) const
    {
        State.BeginActions.Append(Tokens);
    }
};
