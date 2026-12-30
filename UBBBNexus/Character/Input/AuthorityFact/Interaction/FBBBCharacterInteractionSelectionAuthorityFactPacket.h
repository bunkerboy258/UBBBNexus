#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/States/BBBCharacterInteractionSelectionState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/** 已成立的角色装备持有关系 */
struct FBBBCharacterInteractionSelectionAuthorityFactPacket final
{
    /** 本帧累计的装备标识 空标识表示空手 */
    TArray<FName> ItemIds;

    /** 与装备标识对应的持有实例 */
    TArray<uint64> Generations;
    /** 对应的收取进度 */
    TArray<FBBBHandAction> Hands;

    /**
     * 按提交顺序追加本轮输入记录
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterInteractionSelectionAuthorityFactPacket &Other)
    {
        ItemIds.Append(Other.ItemIds);
        Generations.Append(Other.Generations);
        Hands.Append(Other.Hands);
    }

    /** @return 字段数量与实例标识有效 */
    bool IsValid() const
    {
        return !ItemIds.IsEmpty() && ItemIds.Num() == Generations.Num()
            && Hands.Num() == Generations.Num() && !Generations.Contains(uint64(0))
            && !Hands.ContainsByPredicate([](const FBBBHandAction &Hand)
            {
                return (Hand.bDrawing && Hand.bStowing) || !FMath::IsFinite(Hand.StartTime)
                    || (Hand.IsActive() && (!Hand.Serial || !Hand.Revision)) || (Hand.bTransferred && !Hand.IsActive());
            });
    }

    /** @param Context	角色黑板 @return 是否有更新的持有关系 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        const auto &Selection = Context.InteractionSelection;
        for (int32 Index = 0; Index < Generations.Num(); ++Index)
        {
            if (Generations[Index] > Selection.ActiveGeneration
                || (Generations[Index] == Selection.ActiveGeneration && ItemIds[Index] == Selection.ActiveItemId
                    && Hands[Index].Revision > Selection.HandAction.Revision))
            {
                return true;
            }
        }
        return false;
    }

    /** @param Context	角色黑板 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        for (int32 Index = 0; Index < Generations.Num(); ++Index)
        {
            auto &Selection = Context.InteractionSelection;
            const uint64 Generation = Generations[Index];
            if (Generation < Selection.ActiveGeneration
                || (Generation == Selection.ActiveGeneration && (ItemIds[Index] != Selection.ActiveItemId
                    || Hands[Index].Revision <= Selection.HandAction.Revision))
                || (Selection.bHasInteractionRequest && (Generation < Selection.PendingGeneration
                    || (Generation == Selection.PendingGeneration && (ItemIds[Index] != Selection.PendingItemId
                        || Hands[Index].Revision <= Selection.PendingHandAction.Revision)))))
            {
                continue;
            }

            Selection.PendingItemId = ItemIds[Index];
            Selection.PendingGeneration = Generation;
            Selection.PendingHandAction = Hands[Index];
            Selection.bHasInteractionRequest = true;
        }
    }
};
