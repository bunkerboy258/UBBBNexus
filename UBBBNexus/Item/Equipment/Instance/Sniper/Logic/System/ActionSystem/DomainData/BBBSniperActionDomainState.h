#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/DomainData/States/BBBSniperActionInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/DomainData/States/BBBSniperActionState.h"

/** 保存待处理的请求和处理后的动作状态 */
struct FBBBSniperActionDomainState final
{
    /** @return 装备上次处理完动作后留下的状态 */
    const FBBBSniperActionState &ReadSniperActionState() const
    {
        return ActionState;
    }

    /** @return 已经解析好 等动作处理器读取的请求 */
    const FBBBSniperActionInputState &ReadSniperActionInputState() const
    {
        return ActionInputState;
    }

private:
    friend class FBBBSniperActionProcessor;
    friend class FBBBSniperParseProcessor;
    /** 动作处理完留下的状态 */
    FBBBSniperActionState ActionState;

    /** 本轮等待动作处理器读取的请求 */
    FBBBSniperActionInputState ActionInputState;
};
