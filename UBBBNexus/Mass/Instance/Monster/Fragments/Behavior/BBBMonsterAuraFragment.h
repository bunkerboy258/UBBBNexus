#pragma once

#include "MassEntityTypes.h"
#include "BBBMonsterAuraFragment.generated.h"

/** 尸潮狂暴光环在本机刷新的短期加速与抗性 */
USTRUCT()
struct ABBB_EVAC_API FBBBMonsterAuraFragment final : public FMassFragment
{
    GENERATED_BODY()

    /** 光环加速与抗普通受击的结束时间 使用本机世界秒数 */
    float FrenzyEndsAt = 0.0f;

    /** Tank 集体强化技能累计回复的有效生命值（用于抵扣主生命与躯干累计伤害） */
    float HealedHealth = 0.0f;

    /** 上次由 DamageProcessor 结算过的累计治疗量，用于脏检查避免每帧全量重算 */
    float ResolvedHealedHealth = 0.0f;
};
