#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/ActionSystem/DomainData/States/BBBPistolActionInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/ActionSystem/DomainData/States/BBBPistolActionState.h"

/** 保存待处理的请求和处理后的动作状态 */
struct FBBBPistolActionDomainState final
{
    /** @return 装备上次处理完动作后留下的状态 */
    const FBBBPistolActionState &ReadPistolActionState() const
    {
        return ActionState;
    }

    /** @return 已经解析好 等动作处理器读取的请求 */
    const FBBBPistolActionInputState &ReadPistolActionInputState() const
    {
        return ActionInputState;
    }

private:
    friend class FBBBPistolActionProcessor;
    friend class FBBBPistolParseProcessor;
    /** 动作处理完留下的状态 */
    FBBBPistolActionState ActionState;

    /** 本轮等待动作处理器读取的请求 */
    FBBBPistolActionInputState ActionInputState;
};
