#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/NetworkSystem/DomainData/BBBRifleNetworkDomainState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/DomainData/BBBRifleParseDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/BBBRifleActionDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/DomainData/BBBRifleAnimationDomainState.h"

/** 每件装备独立持有一份黑板. Parse 保存请求. Action 保存结果. Animation 和 Network 分别记录各自消费到的位置. */
struct FBBBRifleRuntimeData final
{
    /** 还没解析的输入 */
    FBBBRifleParseDomainState         Parse;

    /** 本轮动作请求和跨帧保留的动作状态 */
    FBBBRifleActionDomainState        Action;

    /** 动画上次已经表现到哪一步 */
    FBBBRifleAnimationDomainState     Animation;

    /** 记录上一份已经发送的结果 */
    FBBBRifleNetworkDomainState       Network;
};
