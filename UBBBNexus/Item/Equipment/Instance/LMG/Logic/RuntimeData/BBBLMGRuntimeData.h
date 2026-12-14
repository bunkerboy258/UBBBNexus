#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/NetworkSystem/DomainData/BBBLMGNetworkDomainState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/ParseSystem/DomainData/BBBLMGParseDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/ActionSystem/DomainData/BBBLMGActionDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/AnimationSystem/DomainData/BBBLMGAnimationDomainState.h"

/** 这件装备自己的运行数据 同型号的其他实例各自保存一份 */
struct FBBBLMGRuntimeData final
{
    /** 还没解析的输入 */
    FBBBLMGParseDomainState Parse;

    /** 本轮动作请求和跨帧保留的动作状态 */
    FBBBLMGActionDomainState Action;

    /** 动画上次已经表现到哪一步 */
    FBBBLMGAnimationDomainState Animation;

    /** 记录上一份已经发送的结果 */
    FBBBLMGNetworkDomainState Network;
};
