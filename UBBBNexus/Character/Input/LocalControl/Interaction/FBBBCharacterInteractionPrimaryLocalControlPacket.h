#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/States/BBBCharacterInteractionInputState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/States/BBBCharacterInteractionUseState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/** 当前主手物品的通用Primary请求 */
struct FBBBCharacterInteractionPrimaryLocalControlPacket final
{
    /** 本次主行为中独立按下的次数 持续按住时为零 */
    int32 PressCount = 0;

    /**
     * 累计本轮独立按下的次数
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterInteractionPrimaryLocalControlPacket &Other)
    {
        PressCount += Other.PressCount;
    }

    /** @return 点击次数是否有效 */
    bool IsValid() const
    {
        return PressCount >= 0;
    }
    /** @param Context	角色输入上下文 @return 是否允许操作当前物品 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return !Context.bIsMirror && Context.Life.bActionsAllowed &&
               !Context.InteractionUse.bBusy && !Context.InteractionInputs.bQuickMelee;
    }
    /** @param Context	角色输入上下文 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.Control.bFirePressed = PressCount > 0;
        Context.InteractionInputs.bPrimary = true;
        Context.InteractionInputs.PrimaryPressCount += PressCount;
    }
};
