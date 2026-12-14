#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PickupSystem/DomainData/States/BBBCharacterPickupState.h"
/** 角色控制端接收待执行的物品交付 */
struct FBBBCharacterPickupGrantLocalControlPacket final
{
    /** 本次接收的全部交付 */
    TArray<FBBBCharacterPickupGrant> Grants;

    /**
     * 按提交顺序追加本轮输入记录
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterPickupGrantLocalControlPacket &Other)
    {
        Grants.Append(Other.Grants);
    }

    /** @return 交付结构是否完整 */
    bool IsValid() const
    {
        for (const auto &Grant : Grants)
        {
            if (!Grant.Drop || !Grant.DropId.IsValid() || Grant.Operation == 0 || Grant.ItemId.IsNone()
                || Grant.Quantity <= 0 || Grant.Quantity > 1000000)
            {
                return false;
            }
        }
        return !Grants.IsEmpty();
    }
    /** @param Context	收到物品的角色 @return 只有本机控制的角色才处理入包 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return !Context.bIsMirror;
    }
    /** @param Context	收到物品的角色 @return 无 把交付记录追加到等待处理的列表 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.Pickup.PendingGrants.Append(Grants);
    }
};
