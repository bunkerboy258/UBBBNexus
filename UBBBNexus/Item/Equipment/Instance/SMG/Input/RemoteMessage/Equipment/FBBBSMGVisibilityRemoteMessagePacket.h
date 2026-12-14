#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/RemoteMessage/Equipment/FBBBEquipmentVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/ActionSystem/DomainData/States/BBBSMGActionState.h"

/** 控制端上报的模型显隐状态 只接受较新的版本 */
struct FBBBSMGVisibilityRemoteMessagePacket final : public FBBBEquipmentVisibilityRemoteMessagePacket<FBBBSMGVisibilityRemoteMessagePacket>
{
    /** @return 结果数组完整且版本有效 */
    bool IsValid() const { return !this->Hidden.IsEmpty() && this->Hidden.Num() == this->Revisions.Num() && !this->Revisions.Contains(uint64(0)); }
    /** @param State 当前事实 @return 允许核对结果版本 */
    bool CanApply(const FBBBSMGActionState &State) const { return true; }
    /** @param State 本装备网格结果 @return 无 */
    void Apply(FBBBSMGActionState &State) const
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
