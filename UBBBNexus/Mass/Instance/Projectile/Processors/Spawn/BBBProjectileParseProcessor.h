#pragma once

#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "BBBProjectileParseProcessor.generated.h"

/** 从实体的输入槽取出出生数据 写入本次飞行要用的初始状态 */
UCLASS()
class ABBB_EVAC_API UBBBProjectileParseProcessor final : public UMassProcessor
{
    GENERATED_BODY()

public:
    /** 在 FrameEnd 的 Parse 组处理已经放进槽里的输入 */
    UBBBProjectileParseProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;

};
