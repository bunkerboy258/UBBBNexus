#pragma once

#include "CoreMinimal.h"

/** 本轮由解析器写入的动作请求. 请求标记只表示输入已被接受 不表示动作已经完成. */
struct FBBBRifleActionInputState final
{
    /** 本帧是否收到装备表现请求 */
    bool bEquipRequested = false;

    /** 本帧是否收到动画禁止开火请求 */
    bool bBlockFireRequested = false;

    /** 本帧是否收到动画允许开火请求 */
    bool bAllowFireRequested = false;

    /** 本帧是否收到开火请求 */
    bool bPrimaryRequested = false;

    /** 本帧新按下的主动作次数 用于半自动单发判定 */
    int32 PrimaryPressCount = 0;

    /** 本帧是否收到换弹请求 */
    bool bReloadRequested = false;

    /** 本帧是否收到装入弹匣通知 */
    bool bLoadMagazineRequested = false;

    /** 本帧是否收到结束换弹通知 */
    bool bInterruptReloadRequested = false;

private:
    friend struct FBBBRifleActionDomainState;

    FBBBRifleActionInputState() = default;
};
