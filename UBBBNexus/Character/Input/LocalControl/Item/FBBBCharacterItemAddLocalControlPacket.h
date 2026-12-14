#pragma once
#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ItemSystem/DomainData/States/BBBCharacterItemOperationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/** 角色获得物品的整次数量请求 */
struct FBBBCharacterItemAddLocalControlPacket final
{
    /** 待获得的型号 */
    TArray<FName> ItemIds;
    /** 各型号对应的数量 */
    TArray<int32> Quantities;
    /** 多型号必须全部成功后才能入包 */
    bool bAllOrNothing = false;
    /** 需要对应结果时逐项提供来源身份 空数组表示无需对应结果 */
    TArray<FBBBCharacterItemAcquisitionKey> Keys;
    /** 本轮每笔整组入包请求的起始下标和数量 */
    TArray<FIntPoint> AtomicGroups;

    /**
     * 按提交顺序追加本轮输入记录
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterItemAddLocalControlPacket &Other)
    {
        if (Other.bAllOrNothing && Other.ItemIds.Num() > 1)
        {
            AtomicGroups.Emplace(ItemIds.Num(), Other.ItemIds.Num());
        }

        ItemIds.Append(Other.ItemIds);
        Quantities.Append(Other.Quantities);
        for (int32 Index = 0; Index < Other.ItemIds.Num(); ++Index)
        {
            Keys.Add(Other.Keys.IsValidIndex(Index)
                ? Other.Keys[Index] : FBBBCharacterItemAcquisitionKey{});
        }
    }

    /** @return 请求结构是否有效 */
    bool IsValid() const
    {
        if (ItemIds.IsEmpty() || ItemIds.Num() != Quantities.Num()
            || (!Keys.IsEmpty() && Keys.Num() != ItemIds.Num()))
        {
            return false;
        }
        for (int32 Index = 0; Index < ItemIds.Num(); ++Index)
        {
            if (ItemIds[Index].IsNone() || Quantities[Index] <= 0 || Quantities[Index] > 1000000)
            {
                return false;
            }
        }
        return true;
    }
    /** @param Context	角色输入上下文 @return 是否拥有真实物品权限 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return !Context.bIsMirror;
    }
    /** @param Context	角色输入上下文 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        for (const FIntPoint &Group : AtomicGroups)
        {
            Context.ItemOperations.AtomicAcquisitionGroups.Add(
                Context.ItemOperations.PendingItemIds.Num() + Group.X, Group.Y);
        }
        Context.ItemOperations.PendingItemIds.Append(ItemIds);
        Context.ItemOperations.PendingQuantities.Append(Quantities);
        for (int32 Index = 0; Index < ItemIds.Num(); ++Index)
        {
            Context.ItemOperations.PendingAcquisitionKeys.Add(Keys.IsEmpty()
                ? FBBBCharacterItemAcquisitionKey{} : Keys[Index]);
        }
    }
};
