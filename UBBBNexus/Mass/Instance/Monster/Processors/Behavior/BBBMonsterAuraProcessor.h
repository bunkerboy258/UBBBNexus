#pragma once

#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "BBBMonsterAuraProcessor.generated.h"

/** 先找出正在释放强化的 Tank 再按距离更新周围普通小怪的强化状态 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterAuraProcessor final : public UMassProcessor
{
    GENERATED_BODY()

public:
    UBBBMonsterAuraProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery MonsterQuery;
    float NextRefreshTime = 0.0f;
};
