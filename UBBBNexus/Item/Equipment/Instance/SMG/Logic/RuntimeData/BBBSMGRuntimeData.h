#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/NetworkSystem/DomainData/BBBSMGNetworkDomainState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/ParseSystem/DomainData/BBBSMGParseDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/ActionSystem/DomainData/BBBSMGActionDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/AnimationSystem/DomainData/BBBSMGAnimationDomainState.h"

/** 这件装备自己的运行数据 同型号的其他实例各自保存一份 */
struct FBBBSMGRuntimeData final
{
    /** 还没解析的输入 */
    FBBBSMGParseDomainState Parse;

    /** 本轮动作请求和跨帧保留的动作状态 */
    FBBBSMGActionDomainState Action;

    /** 动画上次已经表现到哪一步 */
    FBBBSMGAnimationDomainState Animation;

    /** 记录上一份已经发送的结果 */
    FBBBSMGNetworkDomainState Network;
};
