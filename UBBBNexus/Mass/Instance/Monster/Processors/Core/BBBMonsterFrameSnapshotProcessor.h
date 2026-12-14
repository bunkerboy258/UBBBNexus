#pragma once

#include "MassEntityQuery.h"
#include "MassProcessor.h"

#include "BBBMonsterFrameSnapshotProcessor.generated.h"

/** 在 PrePhysics 的 Parse 组采集玩家位置和时间 并准备各类小怪的动画采样数据 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterFrameSnapshotProcessor final : public UMassProcessor
{
    GENERATED_BODY()

public:
    UBBBMonsterFrameSnapshotProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery MonsterQuery;
};
