#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/ActionSystem/DomainData/States/BBBLMGActionInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/ActionSystem/DomainData/States/BBBLMGActionState.h"

/** 保存待处理的请求和处理后的动作状态 */
struct FBBBLMGActionDomainState final
{
    /** @return 装备上次处理完动作后留下的状态 */
    const FBBBLMGActionState &ReadLMGActionState() const
    {
        return ActionState;
    }

    /** @return 已经解析好 等动作处理器读取的请求 */
    const FBBBLMGActionInputState &ReadLMGActionInputState() const
    {
        return ActionInputState;
    }

private:
    friend class FBBBLMGActionProcessor;
    friend class FBBBLMGParseProcessor;
    /** 动作处理完留下的状态 */
    FBBBLMGActionState ActionState;

    /** 本轮等待动作处理器读取的请求 */
    FBBBLMGActionInputState ActionInputState;
};
