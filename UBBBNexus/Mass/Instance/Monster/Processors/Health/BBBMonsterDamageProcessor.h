#pragma once

#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "BBBMonsterDamageProcessor.generated.h"

struct FBBBMonsterDamageTotals;
struct FBBBMonsterBodyPartDefinition;

/** 合并各个来源的累计值 再更新每只小怪的生命 部位和行动能力 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterDamageProcessor final : public UMassProcessor
{
    GENERATED_BODY()

public:
    /** 在物理模拟前的 Decision 组更新生命 受伤表现留给后面的 Damage 组 */
    UBBBMonsterDamageProcessor();

    /**
     * 公开值查询 合并已应用与待解析快照 不暴露 Fragment
     * @param World	目标所属世界
     * @param Entity	目标小怪实体
     * @param Result	累计贡献的值快照
     * @return 是否取得有效目标的快照
     */
    static bool Query(UWorld& World, FMassEntityHandle Entity, TArray<FBBBMonsterDamageTotals>& Result);

    /**
     * @param World	目标世界
     * @param Entity	目标实体
     * @param Part	部位编号
     * @param Result	部位静态参数的值副本
     * @return 是否取得有效配置
     */
    static bool QueryPart(UWorld& World, FMassEntityHandle Entity, uint8 Part, FBBBMonsterBodyPartDefinition& Result);

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;

};
