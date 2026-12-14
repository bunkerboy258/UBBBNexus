#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/NetworkSystem/DomainData/BBBShotgunNetworkDomainState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ParseSystem/DomainData/BBBShotgunParseDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ActionSystem/DomainData/BBBShotgunActionDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/AnimationSystem/DomainData/BBBShotgunAnimationDomainState.h"

/** 这件装备自己的运行数据 同型号的其他实例各自保存一份 */
struct FBBBShotgunRuntimeData final
{
    /** 还没解析的输入 */
    FBBBShotgunParseDomainState Parse;

    /** 本轮动作请求和跨帧保留的动作状态 */
    FBBBShotgunActionDomainState Action;

    /** 动画上次已经表现到哪一步 */
    FBBBShotgunAnimationDomainState Animation;

    /** 记录上一份已经发送的结果 */
    FBBBShotgunNetworkDomainState Network;
};
