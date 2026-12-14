#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "BBBMonsterAvoidanceFragment.generated.h"

/** Detour 速度避让的当前输入与输出 不单独裁决实体位置 */
USTRUCT()
struct ABBB_EVAC_API FBBBMonsterAvoidanceFragment final : public FMassFragment
{
    GENERATED_BODY()

    /** 身体水平半径 */
    float CollisionRadius = 45;
    /** 邻居查询范围 */
    float NeighborSearchRadius = 400;
    /** 分离偏好强度 */
    float AvoidanceWeight = 2;
    /** 希望小怪往哪里走 还没有考虑周围同伴 */
    FVector DesiredVelocity = FVector::ZeroVector;
    /** 避让处理器给出的建议速度 实际位移由 LocomotionProcessor 结合地面情况计算 */
    FVector RecommendedVelocity = FVector::ZeroVector;
    /** 近距离重叠的有界分离速度 */
    FVector SeparationVelocity = FVector::ZeroVector;
    /** 本轮预测涉及的邻居数 */
    int32 NeighborCount = 0;
    /** 本轮速度采样数 */
    int32 VelocitySamples = 0;
    /** 邻居导致推荐速度显著降低 */
    bool bCrowdConstrained = false;
    /** 当前缓存的推荐速度是否可用于分帧复用 */
    bool bHasCachedVelocity = false;
    /** 围攻区侧翼切向绕行的滞回截止时刻 防止逐帧开关引起左右抖动 */
    float FlankUntilTime = -1.0f;
    /** 当前侧翼绕行符号 (+1 或 -1) */
    float FlankSign = 1.0f;
};
