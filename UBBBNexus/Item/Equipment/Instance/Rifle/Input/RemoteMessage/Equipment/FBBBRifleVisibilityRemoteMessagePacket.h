#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/RemoteMessage/Equipment/FBBBEquipmentVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"

/** 控制端上报的网格显隐结果. 每条记录只与独立的 VisibilityRevision 比较. */
struct FBBBRifleVisibilityRemoteMessagePacket final : public FBBBEquipmentVisibilityRemoteMessagePacket<FBBBRifleVisibilityRemoteMessagePacket>
{
    /** 与公共包共用同一合并规则. 解析时已合并的输入直接赋值. */
    void Accumulate(const FBBBRifleVisibilityRemoteMessagePacket &Other)
    {
        FBBBEquipmentVisibilityRemoteMessagePacket<FBBBRifleVisibilityRemoteMessagePacket>::Accumulate(Other);
    }

    /** @return 结果数组完整且版本有效 */
    bool IsValid() const
    {
        return !this->Hidden.IsEmpty() && this->Hidden.Num() == this->Revisions.Num() && !this->Revisions.Contains(uint64(0));
    }

    /**
     * @param State	当前事实
     * @return 允许核对结果版本
     */
    bool CanApply(const FBBBRifleActionState &State) const
    {
        return true;
    }

    /**
     * @param State	本装备网格结果
     * @return 无
     */
    void Apply(FBBBRifleActionState &State) const
    {
        for (int32 Index = 0; Index < this->Revisions.Num(); ++Index)
        {
            if (this->Revisions[Index] > State.VisibilityRevision)
            {
                State.bHide = this->Hidden[Index];
                State.VisibilityRevision = this->Revisions[Index];
            }
        }
    }
};
