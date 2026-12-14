#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/NetworkSystem/DomainData/BBBRevolverNetworkDomainState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ParseSystem/DomainData/BBBRevolverParseDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ActionSystem/DomainData/BBBRevolverActionDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/AnimationSystem/DomainData/BBBRevolverAnimationDomainState.h"

/** 这件装备自己的运行数据 同型号的其他实例各自保存一份 */
struct FBBBRevolverRuntimeData final
{
    /** 还没解析的输入 */
    FBBBRevolverParseDomainState Parse;

    /** 本轮动作请求和跨帧保留的动作状态 */
    FBBBRevolverActionDomainState Action;

    /** 动画上次已经表现到哪一步 */
    FBBBRevolverAnimationDomainState Animation;

    /** 记录上一份已经发送的结果 */
    FBBBRevolverNetworkDomainState Network;
};
