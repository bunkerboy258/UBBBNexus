#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterRagdollNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterInteractionNetworkObservationState.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterLifeNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterDamageNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterDamageInboxState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBAimNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBRunNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBSlideNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBStaminaNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBAccelerationNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterRescueInboxState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterRescueNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterAppearanceNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterPickupInboxState.h"
#include "BBBCharacterNetworkDomainState.generated.h"

class FBBBAimObservationProcessor;
class FBBBRunObservationProcessor;
class FBBBSlideObservationProcessor;
class FBBBStaminaObservationProcessor;
class FBBBCharacterNetworkSystem;

/** 记录哪些变化已经发过 也暂存收到后还没处理的拾取和伤害消息 */
USTRUCT()
struct FBBBCharacterNetworkDomainState final
{
    GENERATED_BODY()

public:
    /** @return 角色连接收到的世界拾取投送 */
    const FBBBCharacterPickupInboxState &ReadCharacterPickupInboxState() const
    {
        return PickupInboxState;
    }
    /** @return 布娃娃结果发送基准 */
    const FBBBCharacterRagdollNetworkObservationState &ReadRagdollNetworkObservationState() const
    {
        return RagdollObservationState;
    }
    /** @return 生命结果发送基准 */
    const FBBBCharacterLifeNetworkObservationState &ReadLifeNetworkObservationState() const
    {
        return LifeObservationState;
    }
    /** @return 独立伤害转送基准 */
    const FBBBCharacterDamageNetworkObservationState &ReadDamageNetworkObservationState() const
    {
        return DamageObservationState;
    }
    /** @return 待投送的独立命中 */
    const FBBBCharacterDamageInboxState &ReadDamageInboxState() const
    {
        return DamageInboxState;
    }
    /** @return 瞄准网络观察状态 */
    const FBBBAimNetworkObservationState &ReadAimNetworkObservationState() const
    {
        return AimObservationState;
    }

    /** @return 跑步网络观察状态 */
    const FBBBRunNetworkObservationState &ReadRunNetworkObservationState() const
    {
        return RunObservationState;
    }

    /** @return 滑铲网络观察状态 */
    const FBBBSlideNetworkObservationState &ReadSlideNetworkObservationState() const
    {
        return SlideObservationState;
    }

    /** @return 体力网络观察状态 */
    const FBBBStaminaNetworkObservationState &ReadStaminaNetworkObservationState() const
    {
        return StaminaObservationState;
    }

    /** @return 加速度同步观察基准 */
    const FBBBAccelerationNetworkObservationState &ReadAccelerationNetworkObservationState() const
    {
        return AccelerationObservationState;
    }


    /** @return 实际持有关系的网络发送基准 */
    const FBBBCharacterInteractionNetworkObservationState &ReadCharacterInteractionNetworkObservationState() const
    {
        return InteractionObservationState;
    }

    /** @return 待路由的救援消息 */
    const FBBBCharacterRescueInboxState &ReadRescueInboxState() const
    {
        return RescueInboxState;
    }
    /** @return 救援发送基准 */
    const FBBBCharacterRescueNetworkObservationState &ReadRescueNetworkObservationState() const
    {
        return RescueObservationState;
    }

    /** @return 外观发送基准 */
    const FBBBCharacterAppearanceNetworkObservationState &ReadAppearanceNetworkObservationState() const
    {
        return AppearanceObservationState;
    }
private:
    friend class FBBBCharacterPickupObservationProcessor;
    /** 拾取网络收件与发送基准 */
    UPROPERTY()
    FBBBCharacterPickupInboxState PickupInboxState;
    friend class FBBBCharacterRagdollObservationProcessor;
    /** 物理当前结果的发送基准 */
    FBBBCharacterRagdollNetworkObservationState RagdollObservationState;
    friend class FBBBCharacterAppearanceObservationProcessor;
    /** 外观结果发送基准 */
    UPROPERTY()
    FBBBCharacterAppearanceNetworkObservationState AppearanceObservationState;
    friend class FBBBAccelerationObservationProcessor;
    /** 加速度当前快照的独立发送基准 */
    UPROPERTY(Transient)
    FBBBAccelerationNetworkObservationState AccelerationObservationState;
    friend class FBBBCharacterRescueObservationProcessor;
    /** 待路由的救援消息 */
    FBBBCharacterRescueInboxState RescueInboxState;
    /** 救援发送基准 */
    FBBBCharacterRescueNetworkObservationState RescueObservationState;
    friend class FBBBCharacterLifeObservationProcessor;
    friend class FBBBCharacterDamageObservationProcessor;
    friend class FBBBCharacterParseSystem;
    /** 生命结果发送基准 */
    FBBBCharacterLifeNetworkObservationState LifeObservationState;
    /** 伤害转送基准 */
    FBBBCharacterDamageNetworkObservationState DamageObservationState;
    /** 待投送的独立命中 */
    FBBBCharacterDamageInboxState DamageInboxState;
    friend class FBBBCharacterInteractionObservationProcessor;
    FBBBCharacterInteractionNetworkObservationState InteractionObservationState;

    friend class FBBBAimObservationProcessor;
    friend class FBBBRunObservationProcessor;
    friend class FBBBSlideObservationProcessor;
    friend class FBBBStaminaObservationProcessor;
    friend class FBBBCharacterNetworkSystem;

    /** 瞄准网络观察状态 */
    UPROPERTY(Transient)
    FBBBAimNetworkObservationState AimObservationState;

    /** 跑步网络观察状态 */
    UPROPERTY(Transient)
    FBBBRunNetworkObservationState RunObservationState;

    /** 滑铲网络观察状态 */
    UPROPERTY(Transient)
    FBBBSlideNetworkObservationState SlideObservationState;

    /** 体力网络观察状态 */
    UPROPERTY(Transient)
    FBBBStaminaNetworkObservationState StaminaObservationState;
};
