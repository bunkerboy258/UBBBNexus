#pragma once

#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/** 救援动画结束时带回这次的操作编号 防止上一轮的通知结束本轮救援 */
struct FBBBCharacterRescueCompleteLocalControlPacket final
{
    /** 通知开始时绑定的救援操作 */
    uint64 OperationId = 0;

    /** 通知开始时绑定的倒地轮次 */
    uint64 DownedRevision = 0;

    /**
     * 保留本轮最后一次提交的值
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterRescueCompleteLocalControlPacket &Other)
    {
        *this = Other;
    }

    /** @return 操作与倒地轮次是否有效 */
    bool IsValid() const
    {
        return OperationId != 0 && DownedRevision != 0;
    }

    /** @param Context	本次输入上下文 @return 是否仍属于当前接受中的救援 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return !Context.bIsMirror && Context.Life.Phase == EBBBCharacterLifePhase::Downed
            && Context.Rescue.bReceiving && Context.Rescue.bAccepted
            && Context.Rescue.OperationId == OperationId
            && Context.Rescue.DownedRevision == DownedRevision
            && Context.Life.DownedRevision == DownedRevision;
    }

    /** @param Context	本次输入上下文 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.RescueInputs.CompletionOperations.Add(OperationId);
        Context.RescueInputs.CompletionRounds.Add(DownedRevision);
    }
};
