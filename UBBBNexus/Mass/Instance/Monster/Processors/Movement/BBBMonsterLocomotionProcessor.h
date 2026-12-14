#pragma once

#include "MassEntityQuery.h"
#include "MassProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMovementFragment.h"
#include "BBBMonsterLocomotionProcessor.generated.h"

struct FBBBMonsterGroundFragment;

/** 统一求解真实位移与速度的主机移动处理器 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterLocomotionProcessor final : public UMassProcessor
{
    GENERATED_BODY()

public:
    /** 创建批量移动处理器 */
    UBBBMonsterLocomotionProcessor();

    /**
     * @param Movement		当前档位与移动参数
     * @param RemainingDistance		到停靠位置的剩余路径长度
     * @param bPatrol		是否为固定步行巡逻
     * @return 经过边界缓冲的目标档位
     */
    static EBBBMonsterGait SelectGait(const FBBBMonsterMovementFragment& Movement, float RemainingDistance, bool bPatrol);

    /**
     * @param Movement		移动参数
     * @param CurrentSpeed		上一帧真实水平速度
     * @param TargetSpeed		当前档位目标速度
     * @param RemainingDistance		到停靠位置的剩余路径长度
     * @param DeltaSeconds		当前更新步长
     * @return 经加减速与制动距离约束的速度
     */
    static float CalculateSpeed(const FBBBMonsterMovementFragment& Movement, float CurrentSpeed, float TargetSpeed, float RemainingDistance, float DeltaSeconds);

    /**
     * @param CurrentRotation		当前逻辑朝向
     * @param HorizontalDelta		本帧主动水平位移
     * @param Velocity		碰撞后的真实速度
     * @param DeltaSeconds		当前更新步长
     * @return 过滤低速修正并限制转身速度的水平朝向
     */
    /** @param DegreesPerSecond	当前姿态角速度上限 @return 有界朝向 */
    static FQuat CalculateFacing(const FQuat& CurrentRotation, const FVector& HorizontalDelta,
        const FVector& Velocity, float DeltaSeconds, float DegreesPerSecond);

    /**
     * @param Current	当前朝向
     * @param Direction	水平目标方向
     * @param DeltaSeconds	本轮步长
     * @param DegreesPerSecond	当前姿态的角速度上限
     * @return 有界的水平朝向
     */
    static FQuat TurnTowards(const FQuat& Current, const FVector& Direction, float DeltaSeconds, float DegreesPerSecond);

    /**
     * @param World		碰撞查询与重力来源
     * @param Movement		逻辑胶囊与地面参数
     * @param Ground		本次支撑结果
     * @param Location		逻辑中心位置
     * @param Velocity		唯一速度状态
     * @param HorizontalDelta		本帧水平移动意图
     * @param DeltaSeconds		完整更新时长
     * @param SupportCheckInterval		静止支撑复查间隔 零表示逐帧查询
     * @param bDead		已死亡的实体落稳后停用逻辑地面查询
     * @param bTryStaticShortcut		符合静态走廊分级的短位移允许合并扫掠
     * @return 无
     */
    static void SolveGroundMotion(UWorld& World, const FBBBMonsterMovementFragment& Movement,
        FBBBMonsterGroundFragment& Ground, FVector& Location, FVector& Velocity,
        const FVector& HorizontalDelta, float DeltaSeconds, double SupportCheckInterval = 0.0,
        bool bDead = false, bool bTryStaticShortcut = false);

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    /** 移动实体查询 */
    FMassEntityQuery MonsterQuery;

    /** 复用 Entity.Index -> GroundMoves 下标直查表，消除每帧 1800 次 TMap 哈希查找 */
    TArray<int32> EntityToMoveSlot;
};
