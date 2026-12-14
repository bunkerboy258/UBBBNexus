#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/States/BBBRifleActionState.h"

/** 隔离本轮请求与已成立的动作结果. 其他系统通过只读接口观察状态. */
struct FBBBRifleActionDomainState final
{
    /** @return 装备上次处理完动作后留下的状态 */
    const FBBBRifleActionState &ReadRifleActionState() const
    {
        return ActionState;
    }

    /** @return 已经解析好 等动作处理器读取的请求 */
    const FBBBRifleActionInputState &ReadRifleActionInputState() const
    {
        return ActionInputState;
    }

private:
    friend class FBBBRifleEquipProcessor;
    friend class FBBBRifleMirrorProcessor;
    friend class FBBBRiflePrimaryActionProcessor;
    friend class FBBBRifleReloadProcessor;
    friend class FBBBRifleActionLifecycleProcessor;
    friend class FBBBRifleParseProcessor;
    /** 动作处理完留下的状态 */
    FBBBRifleActionState ActionState;

    /** 本轮等待动作处理器读取的请求 */
    FBBBRifleActionInputState ActionInputState;
};
