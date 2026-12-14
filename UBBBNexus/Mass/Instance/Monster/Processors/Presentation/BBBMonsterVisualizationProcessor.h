#pragma once


#include "Mass/EntityHandle.h"
#include "MassRepresentationProcessor.h"

#include "BBBMonsterVisualizationProcessor.generated.h"

class UBBBMonsterPresentationDefinition;

/** 为小怪实体创建和更新高精度 Actor 表现 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterVisualizationProcessor final : public UMassVisualizationProcessor
{
    GENERATED_BODY()

public:
    /** 创建小怪可视表现处理器 */
    UBBBMonsterVisualizationProcessor();

protected:
    /** 将小怪标签加入表现查询 */
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

    FMassEntityQuery CrowdQuery;

    /** 记录实体获得高模 Actor 的世界时刻 用于最小驻留保护 消除逐帧销毁重建抖动 */
    TMap<FMassEntityHandle, float> ActorAssignedAtTime;

    /** 已完成 Gibs/Blood/Crowd 后台预热的表现配置集合 */
    TSet<TWeakObjectPtr<const UBBBMonsterPresentationDefinition>> WarmedDefinitions;
};
