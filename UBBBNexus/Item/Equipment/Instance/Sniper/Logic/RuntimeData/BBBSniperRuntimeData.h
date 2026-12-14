#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/NetworkSystem/DomainData/BBBSniperNetworkDomainState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ParseSystem/DomainData/BBBSniperParseDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/DomainData/BBBSniperActionDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/AnimationSystem/DomainData/BBBSniperAnimationDomainState.h"

/** 这件装备自己的运行数据 同型号的其他实例各自保存一份 */
struct FBBBSniperRuntimeData final
{
    /** 还没解析的输入 */
    FBBBSniperParseDomainState Parse;

    /** 本轮动作请求和跨帧保留的动作状态 */
    FBBBSniperActionDomainState Action;

    /** 动画上次已经表现到哪一步 */
    FBBBSniperAnimationDomainState Animation;

    /** 记录上一份已经发送的结果 */
    FBBBSniperNetworkDomainState Network;
};
