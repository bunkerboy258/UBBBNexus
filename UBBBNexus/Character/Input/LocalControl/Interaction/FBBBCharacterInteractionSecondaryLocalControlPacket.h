#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/States/BBBCharacterInteractionInputState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/States/BBBCharacterInteractionUseState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/** 当前主手物品的通用Secondary请求 */
struct FBBBCharacterInteractionSecondaryLocalControlPacket final
{
    /**
     * 无字段请求重复提交只需激活同一槽位
     * @param Other	本次提交的请求
     * @return 无
     */
    void Accumulate(const FBBBCharacterInteractionSecondaryLocalControlPacket &Other)
    {
    }

    /** @return 无数据请求始终有效 */
    bool IsValid() const
    {
        return true;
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
        Context.InteractionInputs.bSecondary = true;
    }
};
