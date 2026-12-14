#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterPickupInboxState.h"
/** 把这次物品是否成功入包的回执交给拾取流程 */
struct FBBBCharacterPickupReceiptRemoteMessagePacket final
{
    /** 本次待投送数据 */
    TArray<FBBBCharacterPickupReceipt> Receipts;

    /**
     * 按提交顺序追加本轮输入记录
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterPickupReceiptRemoteMessagePacket &Other)
    {
        Receipts.Append(Other.Receipts);
    }

    /** @return 是否存在待投送数据 */
    bool IsValid() const
    {
        return !Receipts.IsEmpty();
    }
    /** @param Context	角色输入上下文 @return 是否可进入投送队列 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return true;
    }
    /** @param Context	接收回执的角色 @return 无 保存本次收到的拾取回执 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.PickupInbox.Receipts.Append(Receipts);
    }
};
