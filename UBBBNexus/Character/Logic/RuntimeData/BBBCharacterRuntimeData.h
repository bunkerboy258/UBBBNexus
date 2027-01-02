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
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/DomainData/BBBCharacterCameraDomainState.h"
#include "BBBCharacterRuntimeData.generated.h"

/** 角色运行时黑板. 每个成员持有一个领域的状态. 系统执行顺序由更新管线决定. */
USTRUCT()
struct FBBBCharacterRuntimeData final
{
    GENERATED_BODY()

    //// 物品交付

    /** 等待交付的物品和拾取请求 */
    UPROPERTY(Transient)
    FBBBCharacterPickupDomainState               Pickup;

    //// 本帧上下文与输入

    /** 本帧时间 控制权与网络身份 */
    UPROPERTY(Transient)
    FBBBCharacterExternalDomainState             External;

    /** InputState 保存待解析的请求. ControlState 保存解析后的控制意图. */
    UPROPERTY(Transient)
    FBBBCharacterParseDomainState                Parse;

    /** 本机观察状态 */
    UPROPERTY(Transient)
    FBBBCharacterCameraDomainState Camera;

    //// 动作与身体状态

    /** 瞄准状态与目标 */
    UPROPERTY(Transient)
    FBBBAimDomainState                           Aim;

    /** 移动状态与移动结果 */
    UPROPERTY(Transient)
    FBBBCharacterLocomotionDomainState           Locomotion;

    /** 生命阶段 受击 倒地与救援进度 */
    UPROPERTY(Transient)
    FBBBCharacterLifeDomainState                 Life;

    /** 体力与恢复状态 */
    UPROPERTY(Transient)
    FBBBCharacterStaminaDomainState              Stamina;

    /** 物理接管状态与布偶快照 */
    UPROPERTY(Transient)
    FBBBCharacterPhysicalPresentationDomainState PhysicalPresentation;

    //// 物品与交互

    /** 背包物品位置和快捷栏选择 */
    UPROPERTY(Transient)
    FBBBCharacterItemDomainState                 Item;

    /** 外观参数与已应用的外观 */
    UPROPERTY(Transient)
    FBBBCharacterAppearanceDomainState           Appearance;

    /** 实际持有的物品与交互状态 */
    UPROPERTY(Transient)
    FBBBCharacterInteractionDomainState          Interaction;

    //// 动画与网络

    /** 动画采样结果与待播放的动作 */
    UPROPERTY(Transient)
    FBBBCharacterAnimationDomainState            Animation;

    /** 用于比较状态变化的记录和待处理的网络消息 */
    UPROPERTY(Transient)
    FBBBCharacterNetworkDomainState              Network;
};
