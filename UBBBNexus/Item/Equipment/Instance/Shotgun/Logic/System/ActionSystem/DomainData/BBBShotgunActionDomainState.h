#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ActionSystem/DomainData/States/BBBShotgunActionInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ActionSystem/DomainData/States/BBBShotgunActionState.h"

/** 保存待处理的请求和处理后的动作状态 */
struct FBBBShotgunActionDomainState final
{
    /** @return 装备上次处理完动作后留下的状态 */
    const FBBBShotgunActionState &ReadShotgunActionState() const
    {
        return ActionState;
    }

    /** @return 已经解析好 等动作处理器读取的请求 */
    const FBBBShotgunActionInputState &ReadShotgunActionInputState() const
    {
        return ActionInputState;
    }

private:
    friend class FBBBShotgunActionProcessor;
    friend class FBBBShotgunParseProcessor;
    /** 动作处理完留下的状态 */
    FBBBShotgunActionState ActionState;

    /** 本轮等待动作处理器读取的请求 */
    FBBBShotgunActionInputState ActionInputState;
};
