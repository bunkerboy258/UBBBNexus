#pragma once

#include "MassEntityTypes.h"
#include "BBBMonsterHitRegion.h"
#include "BBBMonsterHitReactionFragment.generated.h"

/** 给受击表现留最近一次命中的部位和位置 累计伤害保存在别处 */
USTRUCT()
struct ABBB_EVAC_API FBBBMonsterHitReactionFragment final : public FMassFragment
{
    GENERATED_BODY()

    /** 命中部位 */
    EBBBMonsterHitRegion Region = EBBBMonsterHitRegion::Torso;
    /** 世界接触点 */
    FVector Position = FVector::ZeroVector;
    /** 世界飞行方向 */
    FVector Direction = FVector::ForwardVector;
    /** 世界表面法线 */
    FVector Normal = FVector::UpVector;
    /** 目标本轮认可的物理冲量总和 */
    FVector ImpactImpulse = FVector::ZeroVector;
    /** 目标本轮认可的速度增量总和 */
    FVector ImpactVelocity = FVector::ZeroVector;
    /** 最近命中之后的秒数 */
    float Age = 10.0f;
    /** 本地响应消费编号 只由目标结果推进 */
    uint32 Serial = 0;
    /** 已提交光效的最新编号 */
    uint32 PublishedSerial = 0;
};
