#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterEnvironmentState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterLifeState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterHitState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterLifeInputState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterDamageDeliveryState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterRescueState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterRescueCandidateState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterRescueInputState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterRescueDeliveryState.h"
#include "BBBCharacterLifeDomainState.generated.h"

/** 保存生命状态和本次倒地的救援进度 受伤和救援请求各自保留 */
USTRUCT()
struct FBBBCharacterLifeDomainState final
{
    GENERATED_BODY()

    /** @return 当前生命结果 */
    const FBBBCharacterLifeState &ReadLifeState() const
    {
        return LifeState;
    }

    /** @return 最近有效命中事实 */
    const FBBBCharacterHitState &ReadHitState() const
    {
        return HitState;
    }

    /** @return 本机环境接触与待递交伤害 */
    const FBBBCharacterEnvironmentState &ReadEnvironmentState() const
    {
        return EnvironmentState;
    }

    /** @return 待消费输入 */
    const FBBBCharacterLifeInputState &ReadLifeInputState() const
    {
        return LifeInputState;
    }

    /** @return 本帧需要投送的命中事实 */
    const FBBBCharacterDamageDeliveryState &ReadDamageDeliveryState() const
    {
        return DamageDeliveryState;
    }

    /** @return 角色救援结果 */
    const FBBBCharacterRescueState &ReadRescueState() const
    {
        return RescueState;
    }

    /** @return 角色救援结果 */
    const FBBBCharacterRescueCandidateState &ReadRescueCandidateState() const
    {
        return RescueCandidateState;
    }

    /** @return 角色救援结果 */
    const FBBBCharacterRescueInputState &ReadRescueInputState() const
    {
        return RescueInputState;
    }

    /** @return 角色救援结果 */
    const FBBBCharacterRescueDeliveryState &ReadRescueDeliveryState() const
    {
        return RescueDeliveryState;
    }

  private:
    friend class FBBBCharacterRescueCandidateProcessor;
    friend class FBBBCharacterRescueHelperProcessor;
    friend class FBBBCharacterRescueTargetProcessor;
    friend class FBBBCharacterRescueMirrorProcessor;
    /** 救援领域独立状态 */
    FBBBCharacterRescueState RescueState;

    /** 救援领域独立状态 */
    FBBBCharacterRescueCandidateState RescueCandidateState;

    /** 救援领域独立状态 */
    FBBBCharacterRescueInputState RescueInputState;

    /** 救援领域独立状态 */
    FBBBCharacterRescueDeliveryState RescueDeliveryState;

    friend class FBBBCharacterLifeProcessor;
    friend class FBBBCharacterEnvironmentProcessor;
    friend class FBBBCharacterParseSystem;

    /** 当前生命结果 */
    FBBBCharacterLifeState LifeState;

    /** 当前有效命中事实 */
    FBBBCharacterHitState HitState;
    /** 仅控制端维护的环境采样 */
    FBBBCharacterEnvironmentState EnvironmentState;

    /** 待处理输入 */
    FBBBCharacterLifeInputState LifeInputState;

    /** 本帧命中投送结果 */
    FBBBCharacterDamageDeliveryState DamageDeliveryState;
};
