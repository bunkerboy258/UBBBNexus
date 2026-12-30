#pragma once

#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/States/BBBCharacterInteractionSelectionState.h"

/** 收取动画交接与结束事件 过期的通知不得推进新动作 */
struct FBBBHandTransferLocalControlPacket final
{
    /** 通知开始时捕获的动作编号 */
    TArray<uint64> Serials;
    /** 结束标识 交接时为假 */
    TArray<bool> Finished;

    /** @param Other	本轮输入 @return 无 */
    void Accumulate(const FBBBHandTransferLocalControlPacket &Other)
    {
        Serials.Append(Other.Serials);
        Finished.Append(Other.Finished);
    }

    /** @return 交接通知结构是否完整 */
    bool IsValid() const
    {
        return !Serials.IsEmpty() && Serials.Num() == Finished.Num() && !Serials.Contains(uint64(0));
    }

    /** @param Context	角色黑板 @return 通知是否仍属本次收取 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        const auto &Hand = Context.InteractionSelection.HandAction;
        return Hand.IsActive() && Serials.Contains(Hand.Serial);
    }

    /** @param Context	角色黑板 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        auto &Selection = Context.InteractionSelection;
        for (int32 Index = 0; Index < Serials.Num(); ++Index)
        {
            if (Serials[Index] != Selection.HandAction.Serial)
            {
                continue;
            }
            if (Finished[Index])
            {
                Selection.FinishSerial = Serials[Index];
            }
            else
            {
                Selection.TransferSerial = Serials[Index];
            }
        }
    }
};
