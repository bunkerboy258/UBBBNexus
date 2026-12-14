#pragma once


#include "Mass/EntityHandle.h"
#include "MassEntityQuery.h"
#include "MassProcessor.h"

#include "BBBMonsterAvoidanceProcessor.generated.h"

/** 先按位置收集邻居 再分块计算每只小怪的建议速度 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterAvoidanceProcessor final : public UMassProcessor
{
    GENERATED_BODY()

public:
    /** 创建小怪局部避让处理器 */
    UBBBMonsterAvoidanceProcessor();

protected:
    /** 配置参与局部避让查询的实体数据 */
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;

    /** 计算连续的安全移动意图与拥挤等待结果 */
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    /** 查询全部小怪实体的 Mass 查询器 */
    FMassEntityQuery MonsterQuery;

    /** 跨帧复用的空间分桶工作记忆 避免每帧重复析构与分配内层数组 */
    using FNeighbor = TTuple<FMassEntityHandle, FVector, FVector, FVector, float, float>;
    TMap<FIntPoint, TArray<FNeighbor>> CachedBuckets;
    TArray<FIntPoint> ActiveBucketKeys;
};
