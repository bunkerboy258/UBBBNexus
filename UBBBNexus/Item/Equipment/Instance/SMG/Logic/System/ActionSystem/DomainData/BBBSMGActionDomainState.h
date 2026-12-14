#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/ActionSystem/DomainData/States/BBBSMGActionInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/ActionSystem/DomainData/States/BBBSMGActionState.h"

/** 保存待处理的请求和处理后的动作状态 */
struct FBBBSMGActionDomainState final
{
    /** @return 装备上次处理完动作后留下的状态 */
    const FBBBSMGActionState &ReadSMGActionState() const
    {
        return ActionState;
    }

    /** @return 已经解析好 等动作处理器读取的请求 */
    const FBBBSMGActionInputState &ReadSMGActionInputState() const
    {
        return ActionInputState;
    }

private:
    friend class FBBBSMGActionProcessor;
    friend class FBBBSMGParseProcessor;
    /** 动作处理完留下的状态 */
    FBBBSMGActionState ActionState;

    /** 本轮等待动作处理器读取的请求 */
    FBBBSMGActionInputState ActionInputState;
};
