#pragma once

#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/** 通过角色连接转交取消消息 保留原操作编号和倒地轮次 */
struct FBBBCharacterRescueEndRemoteMessagePacket final
{
    /** 取消来源 */
    TArray<TWeakObjectPtr<APawn>> CancelSources;
    /** 取消操作标识 */
    TArray<uint64> CancelOperations;
    /** 取消对应倒地轮次 */
    TArray<uint64> CancelRounds;
    /** 消息接收者 */
    TArray<TWeakObjectPtr<APawn>> CancelTargets;

    /**
     * 按提交顺序追加本轮输入记录
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterRescueEndRemoteMessagePacket &Other)
    {
        CancelSources.Append(Other.CancelSources);
        CancelOperations.Append(Other.CancelOperations);
        CancelRounds.Append(Other.CancelRounds);
        CancelTargets.Append(Other.CancelTargets);
    }

    /** @return 数据是否完整 */
    bool IsValid() const
    {
        if (!(!CancelSources.IsEmpty() && CancelOperations.Num() == CancelSources.Num() && CancelRounds.Num() == CancelSources.Num() && CancelTargets.Num() == CancelSources.Num()))
        {
            return false;
        }
        for (int32 Index = 0; Index < CancelSources.Num(); ++Index)
        {
            if (CancelOperations[Index] == 0 || CancelRounds[Index] == 0)
            {
                return false;
            }
        }
        return true;
    }

    /** @param Context	本次输入上下文 @return 是否允许应用 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return true;
    }

    /** @param Context	本次输入上下文 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.RescueInbox.CancelSources.Append(CancelSources);
        Context.RescueInbox.CancelOperations.Append(CancelOperations);
        Context.RescueInbox.CancelRounds.Append(CancelRounds);
        Context.RescueInbox.CancelTargets.Append(CancelTargets);
    }
};
