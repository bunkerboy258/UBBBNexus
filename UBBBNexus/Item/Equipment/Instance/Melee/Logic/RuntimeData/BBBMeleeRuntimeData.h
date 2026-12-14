#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/NetworkSystem/DomainData/BBBMeleeNetworkDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ParseSystem/DomainData/BBBMeleeParseDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ActionSystem/DomainData/BBBMeleeActionDomainState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/AnimationSystem/DomainData/BBBMeleeAnimationDomainState.h"
/** 这件装备自己的运行数据 同型号的其他实例各自保存一份 */
struct FBBBMeleeRuntimeData final
{
    /** 固定输入队列 */
    FBBBMeleeParseDomainState Parse;
    /** 攻击因果结果 */
    FBBBMeleeActionDomainState Action;
    /** 表现消费结果 */
    FBBBMeleeAnimationDomainState Animation;
    /** 记录上一份已经发送的结果 */
    FBBBMeleeNetworkDomainState Network;
};
