#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/NetworkSystem/DomainData/BBBPistolNetworkDomainState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/ParseSystem/DomainData/BBBPistolParseDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/ActionSystem/DomainData/BBBPistolActionDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/AnimationSystem/DomainData/BBBPistolAnimationDomainState.h"

/** 这件装备自己的运行数据 同型号的其他实例各自保存一份 */
struct FBBBPistolRuntimeData final
{
    /** 还没解析的输入 */
    FBBBPistolParseDomainState Parse;

    /** 本轮动作请求和跨帧保留的动作状态 */
    FBBBPistolActionDomainState Action;

    /** 动画上次已经表现到哪一步 */
    FBBBPistolAnimationDomainState Animation;

    /** 记录上一份已经发送的结果 */
    FBBBPistolNetworkDomainState Network;
};
