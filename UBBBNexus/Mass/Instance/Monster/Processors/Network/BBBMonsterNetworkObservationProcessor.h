#pragma once

#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "BBBMonsterNetworkObservationProcessor.generated.h"

/** 读取小怪的移动和行为变化 交给负责网络同步的对象 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterNetworkObservationProcessor final : public UMassProcessor
{
    GENERATED_BODY()

public:
    /** 在物理模拟前等待碰撞组完成再处理网络同步 */
    UBBBMonsterNetworkObservationProcessor();

    /**
     * @param World		所属世界
     * @param Entity	本机实体句柄
     * @param Result	跨机出生身份
     * @return 是否取得有效身份
     */
    static bool QueryIdentity(UWorld& World, FMassEntityHandle Entity, FGuid& Result);

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;
    /** 发送节流 不是玩法时间 */
    float NextPublishTime = 0.0f;
};
