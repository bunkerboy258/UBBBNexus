#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/States/BBBMinigunActionState.h"

/** 保存待处理的请求和处理后的动作状态 */
struct FBBBMinigunActionDomainState final
{
    /** @return 装备上次处理完动作后留下的状态 */
    const FBBBMinigunActionState &ReadMinigunActionState() const
    {
        return ActionState;
    }

    /** @return 已经解析好 等动作处理器读取的请求 */
    const FBBBMinigunActionInputState &ReadMinigunActionInputState() const
    {
        return ActionInputState;
    }

private:
    friend class FBBBMinigunActionProcessor;
    friend class FBBBMinigunParseProcessor;
    /** 动作处理完留下的状态 */
    FBBBMinigunActionState ActionState;

    /** 本轮等待动作处理器读取的请求 */
    FBBBMinigunActionInputState ActionInputState;
};
