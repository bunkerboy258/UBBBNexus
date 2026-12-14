#pragma once

#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "BBBProjectileLifetimeProcessor.generated.h"

/** 碰撞和显示都处理完以后 回收已经结束的弹丸 */
UCLASS()
class ABBB_EVAC_API UBBBProjectileLifetimeProcessor final : public UMassProcessor
{
    GENERATED_BODY()

public:
    /** 在 FrameEnd 的 Lifetime 组检查回收请求 */
    UBBBProjectileLifetimeProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;

};
