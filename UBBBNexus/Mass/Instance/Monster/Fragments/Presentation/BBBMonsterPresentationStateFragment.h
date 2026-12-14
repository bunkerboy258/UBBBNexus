#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehavior.h"

#include "BBBMonsterPresentationStateFragment.generated.h"

/** 给模型和动画读取的行为 速度和动作进度 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBMonsterPresentationStateFragment final : public FMassFragment
{
    GENERATED_BODY()

    /** 提供给表现层的状态 */
    EBBBMonsterBehavior State = EBBBMonsterBehavior::Idle;

    /** 提供给表现层的移动速度 */
    float Speed = 0.0f;

    /** 提供给表现层的状态进入时间 */
    float StateEnteredTime = 0.0f;

    /** 对应逻辑动作的独立编号 */
    uint32 ActionId = 0;

    /** 非循环动作的归一化动画位置 */
    float ActionProgress = 0.0f;

    /** 当前循环相位 不保留动作历史 */
    float LoopPhase = 0.0f;

    /** 已应用到当前循环的出生身份种子 */
    uint32 LoopSeed = 0;

    /** 从追击/攻击切回脱战状态时的错峰表现延迟截止时刻（仅影响表现层切换，不延迟逻辑） */
    float CalmTransitionAt = -1.0f;

    /** 已排期错峰延迟的逻辑动作编号 */
    uint32 CalmTransitionActionId = 0;
};
