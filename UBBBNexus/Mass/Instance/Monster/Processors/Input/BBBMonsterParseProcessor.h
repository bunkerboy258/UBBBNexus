#pragma once

#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "BBBMonsterParseProcessor.generated.h"

/** 检查本轮收到的声音 行动快照和命中输入 各自写入对应的小怪数据 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterParseProcessor final : public UMassProcessor
{
    GENERATED_BODY()

public:
    /** 在物理模拟前的 Parse 组读取输入 */
    UBBBMonsterParseProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;

};
