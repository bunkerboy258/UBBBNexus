#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/DomainData/BBBCharacterPhysicalPresentationDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/DomainData/BBBAimDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/BBBCharacterInteractionDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/BBBCharacterLocomotionDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/ExternalDomain/BBBCharacterExternalDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/BBBCharacterAnimationDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/BBBCharacterNetworkDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/BBBCharacterParseDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ItemSystem/DomainData/BBBCharacterItemDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/BBBCharacterLifeDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/StaminaSystem/DomainData/BBBCharacterStaminaDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/DomainData/BBBCharacterAppearanceDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PickupSystem/DomainData/BBBCharacterPickupDomainState.h"
#include "BBBCharacterRuntimeData.generated.h"

/** 每个角色各自保存一份运行数据 下面分开记录本轮的请求和需要跨帧保留的状态 */
USTRUCT()
struct FBBBCharacterRuntimeData final
{
    GENERATED_BODY()
    /** 正在处理的拾取和等待交付的物品 */
    UPROPERTY(Transient)
    FBBBCharacterPickupDomainState Pickup;

    /** 本帧共用的时间 控制权和网络身份 */
    UPROPERTY(Transient)
    FBBBCharacterExternalDomainState External;

    /** 还没处理的输入包和已经解析出的控制状态 */
    UPROPERTY(Transient)
    FBBBCharacterParseDomainState Parse;

    /** 角色瞄准状态 */
    UPROPERTY(Transient)
    FBBBAimDomainState Aim;

    /** 角色移动状态 */
    UPROPERTY(Transient)
    FBBBCharacterLocomotionDomainState Locomotion;

    /** 角色的生命 受击 倒地和救援进度 */
    UPROPERTY(Transient)
    FBBBCharacterLifeDomainState Life;

    /** 角色体力结果 */
    UPROPERTY(Transient)
    FBBBCharacterStaminaDomainState Stamina;

    /** 物理接管期间的身体状态和布偶快照 */
    UPROPERTY(Transient)
    FBBBCharacterPhysicalPresentationDomainState PhysicalPresentation;

    /** 背包里有什么 快捷栏选中了哪一格 */
    UPROPERTY(Transient)
    FBBBCharacterItemDomainState Item;
    /** 角色外观结果与参数 */
    UPROPERTY(Transient)
    FBBBCharacterAppearanceDomainState Appearance;

    /** 角色手上实际拿着什么 和背包里的选择分开记录 */
    UPROPERTY(Transient)
    FBBBCharacterInteractionDomainState Interaction;

    /** 动画系统采集的状态和交给动画实例的动作 */
    UPROPERTY(Transient)
    FBBBCharacterAnimationDomainState Animation;

    /** 用来比较前后变化的记录和待处理的网络消息 */
    UPROPERTY(Transient)
    FBBBCharacterNetworkDomainState Network;
};
