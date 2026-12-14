#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ActionSystem/DomainData/States/BBBRevolverActionInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ActionSystem/DomainData/States/BBBRevolverActionState.h"

/** 保存待处理的请求和处理后的动作状态 */
struct FBBBRevolverActionDomainState final
{
    /** @return 装备上次处理完动作后留下的状态 */
    const FBBBRevolverActionState &ReadRevolverActionState() const
    {
        return ActionState;
    }

    /** @return 已经解析好 等动作处理器读取的请求 */
    const FBBBRevolverActionInputState &ReadRevolverActionInputState() const
    {
        return ActionInputState;
    }

private:
    friend class FBBBRevolverActionProcessor;
    friend class FBBBRevolverParseProcessor;
    /** 动作处理完留下的状态 */
    FBBBRevolverActionState ActionState;

    /** 本轮等待动作处理器读取的请求 */
    FBBBRevolverActionInputState ActionInputState;
};
