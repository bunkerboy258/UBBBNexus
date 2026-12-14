#pragma once

#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/** 玩家开始救援 先记下请求 目标由救援处理器检查 */
struct FBBBCharacterRescueBeginLocalControlPacket final
{

    /** @return 数据是否完整 */
    bool IsValid() const
    {
        return true;
    }

    /** @param Context	本次输入上下文 @return 是否允许应用 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return !Context.bIsMirror && Context.Life.Phase == EBBBCharacterLifePhase::Alive;
    }

    /** @param Context	本次输入上下文 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.RescueInputs.bBegin = true;
    }
};
