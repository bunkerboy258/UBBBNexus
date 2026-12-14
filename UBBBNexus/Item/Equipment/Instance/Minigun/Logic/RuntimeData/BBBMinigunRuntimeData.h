#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/NetworkSystem/DomainData/BBBMinigunNetworkDomainState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ParseSystem/DomainData/BBBMinigunParseDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/BBBMinigunActionDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/AnimationSystem/DomainData/BBBMinigunAnimationDomainState.h"

/** 这件装备自己的运行数据 同型号的其他实例各自保存一份 */
struct FBBBMinigunRuntimeData final
{
    /** 还没解析的输入 */
    FBBBMinigunParseDomainState Parse;

    /** 本轮动作请求和跨帧保留的动作状态 */
    FBBBMinigunActionDomainState Action;

    /** 动画上次已经表现到哪一步 */
    FBBBMinigunAnimationDomainState Animation;

    /** 记录上一份已经发送的结果 */
    FBBBMinigunNetworkDomainState Network;
};
