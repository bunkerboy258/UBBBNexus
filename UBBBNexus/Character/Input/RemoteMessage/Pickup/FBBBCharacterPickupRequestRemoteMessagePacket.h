#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterPickupInboxState.h"
/** 记录玩家想领取哪个世界物品 等待转交给对应对象 */
struct FBBBCharacterPickupRequestRemoteMessagePacket final
{
    /** 本次待投送数据 */
    TArray<FBBBCharacterPickupRequest> Requests;

    /**
     * 按提交顺序追加本轮输入记录
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterPickupRequestRemoteMessagePacket &Other)
    {
        Requests.Append(Other.Requests);
    }

    /** @return 是否存在待投送数据 */
    bool IsValid() const
    {
        return !Requests.IsEmpty();
    }
    /** @param Context	角色输入上下文 @return 是否可进入投送队列 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return true;
    }
    /** @param Context	接收请求的角色 @return 无 保存本次收到的领取请求 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.PickupInbox.Requests.Append(Requests);
    }
};
