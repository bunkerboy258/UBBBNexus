#pragma once

#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "BBBProjectileCollisionProcessor.generated.h"

/** 本机负责的弹丸检查实际命中 远端的副本按距离安排检测 只还原表现 */
UCLASS()
class ABBB_EVAC_API UBBBProjectileCollisionProcessor final : public UMassProcessor
{
    GENERATED_BODY()

public:
    /** 在 FrameEnd 等这轮位置更新完再检测 */
    UBBBProjectileCollisionProcessor();

    static const FName ProjectileProxyTag;
    static const FName ProjectileDetailTag;
#if WITH_DEV_AUTOMATION_TESTS
    static uint32 ReadLocalMonsterBulletHits();
#endif

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;

    /** 近中远三档游标 下一帧从该下标继续 */
    int32 TierCursor[3] = {};
};
