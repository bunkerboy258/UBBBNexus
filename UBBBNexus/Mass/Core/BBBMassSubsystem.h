#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "MassEntityManager.h"
#include "MassEntitySubsystem.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassCollisionBody.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProjectileSpawnBatch.h"
#include "BBBMassSubsystem.generated.h"

class UMassEntityConfigAsset;
class UMassProcessor;
struct FBBBMonsterSpawnRequestLocalControlPacket;
struct FBBBMonsterSpawnPauseLocalControlPacket;
struct FBBBMonsterSpawnResumeLocalControlPacket;
struct FBBBMonsterSpawnStopLocalControlPacket;
struct FConstStructView;
struct FBBBMonsterDirectorInitializeLocalControlPacket;
struct FBBBMonsterDirectorStartLocalControlPacket;
struct FBBBMonsterDirectorStopLocalControlPacket;
struct FBBBMonsterDirectorSetDynamicHordePausedLocalControlPacket;
struct FBBBMonsterDirectorTriggerEventWaveLocalControlPacket;
struct FBBBMonsterDirectorStopEventWaveLocalControlPacket;
struct FBBBProjectileSpawnLocalControlPacket;
struct FBBBMonsterDamageLocalControlPacket;
struct FBBBMonsterDamageTotalsRemoteMessagePacket;
struct FBBBMonsterDamageTotals;
struct FBBBMonsterDestructionContribution;
struct FBBBMonsterBodyPartDefinition;
struct FBBBMonsterStateAuthorityFactPacket;
struct FBBBMonsterSoundLocalControlPacket;
struct FBBBSlimeSpawnLocalControlPacket;
struct FBBBSlimeStateAuthorityFactPacket;

/** 管理当前世界的实体创建和回收 外部通过句柄查询实体或递交输入 */
UCLASS()
class ABBB_EVAC_API UBBBMassSubsystem final : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /**
     * @param Config	弹丸实体模板
     * @param Packets	按出生顺序排列的完整批次
     * @return 无 只把这一批排进队列 等世界帧尾再取实体并提交输入
     */
    void QueueProjectileSpawnBatch(const UMassEntityConfigAsset& Config, TArray<FBBBProjectileSpawnLocalControlPacket>&& Packets);

    /**
     * @param Config	实体模板配置
     * @return 创建的实体句柄
     */
    FMassEntityHandle CreateEntity(const UMassEntityConfigAsset& Config);

    /**
     * @param Config		实体模板
     * @param Count		批量创建数量
     * @param SpawnData	初始化纯值数据
     * @param Initializer	出生初始化处理器
     * @param Result		实际创建句柄
     * @return 是否成功完成批量创建
     */
    bool CreateEntities(const UMassEntityConfigAsset& Config, int32 Count, FConstStructView SpawnData,
        TSubclassOf<UMassProcessor> Initializer, TArray<FMassEntityHandle>& Result);

    /**
     * @param Config	弹丸实体模板
     * @param Count	需要的数量
     * @param Result	池中复用或新创建的句柄
     * @return 是否立即拿到了所需数量的实体 这一步还没有提交出生输入
     */
    bool AcquireProjectiles(const UMassEntityConfigAsset& Config, int32 Count, TArray<FMassEntityHandle>& Result);

    /**
     * @param Entity	结束飞行的弹丸
     * @return 无 优先回池 池满则销毁
     */
    void ReleaseProjectile(FMassEntityHandle Entity);

    /**
     * @param Entity	待回收实体
     * @return 无返回值
     */
    void DestroyEntity(FMassEntityHandle Entity);

    /** 清空本帧逻辑碰撞缓存 */
    void BeginCollisionFrame();

    /**
     * @param Body	当前球体快照
     * @return 无
     */
    void AddCollisionBody(const FBBBMassCollisionBody& Body);

    /**
     * @param Start	扫掠起点
     * @param End	扫掠终点
     * @param Radius	扫掠半径
     * @param Ignored	本次扫掠忽略的实体
     * @param HitEntity	最近命中实体
     * @param HitTime	线段归一化命中时间
     * @param HitPosition	世界空间表面接触点
     * @param HitNormal	世界空间表面外法线
     * @param HitSurface	目标发布的物理表面类型
     * @return 是否命中逻辑球体
     */
    /**
     * @param HitPart	目标实例发布的部位编号 Core 原样返回
     * @return 沿用连续扫掠结果
     */
    bool TraceEntities(const FVector& Start, const FVector& End, float Radius,
        TConstArrayView<FMassEntityHandle> Ignored, FMassEntityHandle& HitEntity, float& HitTime,
        FVector& HitPosition, FVector& HitNormal, EPhysicalSurface& HitSurface, uint8& HitPart) const;

    /**
     * @param Center	查询中心
     * @param Radius	查询半径
     * @param Results	每个实体距离中心最近的相交碰撞体
     * @return 无
     */
    void OverlapEntities(const FVector& Center, float Radius, TArray<FBBBMassCollisionBody>& Results) const;

    /**
     * 查询包含尚未消费输入的累计贡献快照 不暴露目标 Fragment
     * @param Entity	目标小怪实体
     * @param Result	已应用与待解析的累计贡献 当前结果按玩家身份排序
     * @return 是否取得有效目标的快照
     */
    bool QueryDamage(FMassEntityHandle Entity, TArray<FBBBMonsterDamageTotals>& Result) const;

    /**
     * @param Entity	目标实体
     * @param Part	部位编号
     * @param Result	目标公开的静态参数副本
     * @return 是否取得有效配置
     */
    bool QueryMonsterBodyPart(FMassEntityHandle Entity, uint8 Part, FBBBMonsterBodyPartDefinition& Result) const;

    /** @param Entity 目标实体 @param Position 世界接触点 @param Direction 入射方向 @param Strength 已成立强度 @param Result 本玩家当前贡献 @return 是否选定毁伤区域 */
    bool QueryMonsterDestruction(FMassEntityHandle Entity, const FVector& Position, const FVector& Direction,
        float Strength, FBBBMonsterDestructionContribution& Result) const;

    /**
     * @param Entity	目标实体
     * @param Result	跨机出生身份
     * @return 是否取得有效的小怪身份
     */
    bool QueryMonsterInstanceId(FMassEntityHandle Entity, FGuid& Result) const;

    /** @param FootPosition 玩家脚底世界位置 @param Radius 水平接触半径 @param DamagePerSecond 最强每秒伤害 @param SpeedScale 最强减速倍率 @return 是否接触有效粘液 */
    bool QuerySlimeExposure(const FVector& FootPosition, float Radius, float& DamagePerSecond, float& SpeedScale) const;

    /**
     * @param Entity	目标实体
     * @param Packet	交给目标的输入 具体类型决定覆盖 追加或合并
     * @return 是否已经放入目标的输入槽 最终是否生效还要等处理器检查
     */
    template<typename TPacket>
    bool SubmitInput(FMassEntityHandle Entity, TPacket&& Packet)
    {
        return RouteInput(Entity, Forward<TPacket>(Packet));
    }

private:
    friend class UBBBMonsterSpawnPreparationSubsystem;

    /** 仅允许僵尸池网关调用的内部实体创建通道 */
    FMassEntityHandle CreateMonsterEntityInternal(const UMassEntityConfigAsset& Config);
    bool CreateMonsterEntitiesInternal(const UMassEntityConfigAsset& Config, int32 Count, FConstStructView SpawnData,
        TSubclassOf<UMassProcessor> Initializer, TArray<FMassEntityHandle>& Result);

    void FlushProjectileSpawnBatches(UWorld* World, ELevelTick TickType, float DeltaSeconds);

    /** 本世界待创建的弹丸批次 */
    TArray<FBBBMassProjectileSpawnBatch> PendingProjectileSpawnBatches;

    /** 世界帧尾调度绑定 */
    FDelegateHandle ProjectileSpawnTickHandle;

    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterSpawnRequestLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterSpawnPauseLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterSpawnResumeLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterSpawnStopLocalControlPacket& Packet);

    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorInitializeLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorStartLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorStopLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorSetDynamicHordePausedLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorTriggerEventWaveLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorStopEventWaveLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBProjectileSpawnLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterDamageLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterDamageTotalsRemoteMessagePacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterStateAuthorityFactPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBMonsterSoundLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBSlimeSpawnLocalControlPacket& Packet);
    bool RouteInput(FMassEntityHandle Entity, const FBBBSlimeStateAuthorityFactPacket& Packet);

    /** 每帧重建的空间桶 不持有实体玩法状态 复用内层数组容量避免每帧反复堆分配 */
    TMap<FIntPoint, TArray<FBBBMassCollisionBody>> CollisionCells;
    TArray<FIntPoint> ActiveCollisionCellKeys;

    /** 弹丸模板到空闲实体 */
    TMap<const UMassEntityConfigAsset*, TArray<FMassEntityHandle>> ProjectilePool;

    /** 活动或池中弹丸所属模板 */
    TMap<FMassEntityHandle, const UMassEntityConfigAsset*> ProjectileConfigs;
};
