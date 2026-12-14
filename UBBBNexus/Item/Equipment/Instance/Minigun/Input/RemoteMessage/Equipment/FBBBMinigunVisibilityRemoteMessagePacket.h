#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/RemoteMessage/Equipment/FBBBEquipmentVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionState.h"

/** 控制端上报的模型显隐状态 只接受较新的版本 */
struct FBBBMinigunVisibilityRemoteMessagePacket final : public FBBBEquipmentVisibilityRemoteMessagePacket<FBBBMinigunVisibilityRemoteMessagePacket>
{
    /** 与公共包共用同一合并规则. 解析时已合并的输入直接赋值. */
    void Accumulate(const FBBBMinigunVisibilityRemoteMessagePacket &Other)
    {
        FBBBEquipmentVisibilityRemoteMessagePacket<FBBBMinigunVisibilityRemoteMessagePacket>::Accumulate(Other);
    }

    /** @return 结果数组完整且版本有效 */
    bool IsValid() const { return !this->Hidden.IsEmpty() && this->Hidden.Num() == this->Revisions.Num() && !this->Revisions.Contains(uint64(0)); }
    /** @param State 当前事实 @return 允许核对结果版本 */
    bool CanApply(const FBBBMinigunActionState &State) const { return true; }
    /** @param State 本装备网格结果 @return 无 */
    void Apply(FBBBMinigunActionState &State) const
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
