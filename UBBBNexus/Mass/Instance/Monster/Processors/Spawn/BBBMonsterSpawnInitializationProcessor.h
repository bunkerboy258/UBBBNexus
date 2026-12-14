#pragma once
#include "MassEntityQuery.h"
#include "MassProcessor.h"
#include "BBBMonsterSpawnInitializationProcessor.generated.h"

/** 批量创建小怪时先写入每只的位置和归属 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterSpawnInitializationProcessor final : public UMassProcessor
{
    GENERATED_BODY()
public:
    /** 由创建这批实体的代码调用 不跟着每帧自动执行 */
    UBBBMonsterSpawnInitializationProcessor();
protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;
private:
    /** 当前创建批次的小怪 */
    FMassEntityQuery SpawnQuery;
};
