#pragma once

#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "BBBProjectileMovementProcessor.generated.h"

/** 记下移动前的位置 再按本轮时间更新速度和位置 */
UCLASS()
class ABBB_EVAC_API UBBBProjectileMovementProcessor final : public UMassProcessor
{
    GENERATED_BODY()

public:
    /** 在 FrameEnd 的 Movement 组执行 允许安排到工作线程 */
    UBBBProjectileMovementProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;

};
