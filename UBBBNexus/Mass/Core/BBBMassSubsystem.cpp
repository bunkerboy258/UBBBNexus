#include "BBBWork/UBBBNexus/Mass/Core/BBBMassSubsystem.h"

#include "MassEntityConfigAsset.h"
#include "MassEntityTemplate.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Traits/BBBMonsterTrait.h"
#include "MassSpawnerSubsystem.h"
#include "MassCommands.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Spawn/BBBMonsterSpawnInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterDirectorInputFragment.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Spawn/BBBProjectileSpawnInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Movement/BBBProjectileMotionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Collision/BBBProjectileCollisionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Lifetime/BBBProjectileLifetimeFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Presentation/BBBProjectilePresentationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Input/LocalControl/Spawn/FBBBProjectileSpawnLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterPerceptionInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Health/BBBMonsterDamageProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Collision/BBBMonsterCollisionProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Network/BBBMonsterNetworkObservationProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Presentation/BBBMonsterDestructionSystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Slime/Fragments/BBBSlimeInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Slime/Processors/BBBSlimeProcessor.h"

namespace
{
    constexpr float CollisionCellSize = 250.0f;

    template<typename TPacket>
    bool WriteInputSlot(UWorld& World, FMassEntityHandle Entity, const TPacket& Packet)
    {
        UMassEntitySubsystem* Entities = World.GetSubsystem<UMassEntitySubsystem>();
        if (!ensureMsgf(IsInGameThread() && Entities != nullptr, TEXT("Mass 输入必须在游戏线程投递")))
        {
            return false;
        }

        FMassEntityManager& Manager = Entities->GetMutableEntityManager();
        // 从交出句柄到这里接收输入之间 实体可能已经回收 先检查是不是原来那一个
        if (!Manager.IsEntityValid(Entity))
        {
            return false;
        }

        // 包声明了要写哪种 Fragment 从目标身上取到对应的数据再选槽
        auto* Slots = Manager.GetFragmentDataPtr<typename TPacket::FInputFragment>(Entity);
        if (!ensureMsgf(Slots != nullptr, TEXT("Mass 目标缺少对应输入片段")))
        {
            return false;
        }

        auto& Slot = Slots->template GetSlot<TPacket>();
        // 两次命中可能赶在同一轮解析之前到达 后一次不能把前一次挤掉
        if constexpr (std::is_same_v<TPacket, FBBBMonsterDamageLocalControlPacket>)
        {
            if (Slot.bActive)
            {
                Slot.Packet.Hits.Append(Packet.Hits);
                return true;
            }
        }
        // 远端发来的是累计值 同一个实例收到多份时要按来源合并
        if constexpr (std::is_same_v<TPacket, FBBBMonsterDamageTotalsRemoteMessagePacket>)
        {
            if (Slot.bActive && Slot.Packet.InstanceId == Packet.InstanceId)
            {
                for (const auto& Value : Packet.Contributions)
                {
                    Slot.Packet.Include(Value);
                }
                for (const auto& Suppressed : Packet.SuppressedHitSequences)
                {
                    auto& Current = Slot.Packet.SuppressedHitSequences.FindOrAdd(Suppressed.Key);
                    Current = FMath::Max(Current, Suppressed.Value);
                }
                return true;
            }
        }
        // 第一次收到输入或只需要最新状态时 直接保存这一份包
        Slot.Packet = Packet;
        Slot.bActive = true;
        return true;
    }

    FIntPoint CollisionCell(const FVector& Position)
    {
        return FIntPoint(
            FMath::FloorToInt(Position.X / CollisionCellSize),
            FMath::FloorToInt(Position.Y / CollisionCellSize));
    }
}

bool UBBBMassSubsystem::QuerySlimeExposure(const FVector& FootPosition, const float Radius,
    float& DamagePerSecond, float& SpeedScale) const
{
    return UBBBSlimeProcessor::QueryExposure(*GetWorld(), FootPosition, Radius, DamagePerSecond, SpeedScale);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBSlimeSpawnLocalControlPacket& Packet)
{
    return GetWorld()->GetNetMode() != NM_Client && WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBSlimeStateAuthorityFactPacket& Packet)
{
    return GetWorld()->GetNetMode() == NM_Client && WriteInputSlot(*GetWorld(), Entity, Packet);
}


bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorInitializeLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterSpawnRequestLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterSpawnPauseLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterSpawnResumeLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterSpawnStopLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorStartLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorStopLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorSetDynamicHordePausedLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorTriggerEventWaveLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterDirectorStopEventWaveLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::CreateEntities(const UMassEntityConfigAsset& Config, const int32 Count, FConstStructView SpawnData,
    TSubclassOf<UMassProcessor> Initializer, TArray<FMassEntityHandle>& Result)
{
    if (!ensureMsgf(!Config.GetConfig().FindTrait(UBBBMonsterTrait::StaticClass(), true),
        TEXT("[BBBMass] 禁止绕过导演与僵尸池网关直接批量创建僵尸模板 %s"), *Config.GetPathName()))
    {
        Result.Reset();
        return false;
    }
    return CreateMonsterEntitiesInternal(Config, Count, SpawnData, Initializer, Result);
}

bool UBBBMassSubsystem::CreateMonsterEntitiesInternal(const UMassEntityConfigAsset& Config, const int32 Count, FConstStructView SpawnData,
    TSubclassOf<UMassProcessor> Initializer, TArray<FMassEntityHandle>& Result)
{
    Result.Reset();
    UMassSpawnerSubsystem* Spawner = GetWorld()->GetSubsystem<UMassSpawnerSubsystem>();
    // 这里要立即分配实体 得等管理器遍历完才能在游戏线程创建
    if (!IsInGameThread() || !Spawner || Count <= 0 || Spawner->GetEntityManagerChecked().IsProcessing())
    {
        ensureMsgf(false, TEXT("Mass 批量创建必须位于游戏线程安全时机"));
        return false;
    }
    const FMassEntityTemplate& Template = Config.GetOrCreateEntityTemplate(*GetWorld());
    if (!Template.IsValid())
    {
        return false;
    }
    if (!Initializer && SpawnData.IsValid())
    {
        ensureMsgf(false, TEXT("带出生数据的批量创建必须提供初始化处理器"));
        return false;
    }
    auto Creation = Initializer
        ? Spawner->SpawnEntities(Template.GetTemplateID(), Count, SpawnData, Initializer, Result)
        : Spawner->SpawnEntities(Template, Count, Result);
    return Creation.IsValid() && Result.Num() == Count;
}

void UBBBMassSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    // 世界结束本轮 Tick 时再检查排队的批次 直接申请实体走 AcquireProjectiles
    ProjectileSpawnTickHandle = FWorldDelegates::OnWorldTickEnd.AddUObject(this, &UBBBMassSubsystem::FlushProjectileSpawnBatches);
}

void UBBBMassSubsystem::Deinitialize()
{
    FWorldDelegates::OnWorldTickEnd.Remove(ProjectileSpawnTickHandle);
    PendingProjectileSpawnBatches.Reset();
    CollisionCells.Reset();
    ActiveCollisionCellKeys.Reset();
    Super::Deinitialize();
}

void UBBBMassSubsystem::QueueProjectileSpawnBatch(const UMassEntityConfigAsset& Config,
    TArray<FBBBProjectileSpawnLocalControlPacket>&& Packets)
{
    if (!ensure(IsInGameThread()) || Packets.IsEmpty())
    {
        return;
    }
    PendingProjectileSpawnBatches.Add({TStrongObjectPtr<const UMassEntityConfigAsset>(&Config), MoveTemp(Packets)});
}

void UBBBMassSubsystem::FlushProjectileSpawnBatches(UWorld* World, ELevelTick, float)
{
    if (World != GetWorld() || PendingProjectileSpawnBatches.IsEmpty())
    {
        return;
    }
    auto* Spawner = World->GetSubsystem<UMassSpawnerSubsystem>();
    // 管理器还在处理实体时保留队列 下一次世界帧尾再试
    if (!Spawner || Spawner->GetEntityManagerChecked().IsProcessing())
    {
        return;
    }

    // 只取走目前排队的批次 处理期间新来的请求仍放在原队列
    auto Batches = MoveTemp(PendingProjectileSpawnBatches);
    PendingProjectileSpawnBatches.Reset();
    TArray<FMassEntityHandle> Entities;
    for (const auto& Batch : Batches)
    {
        bool bSubmitted = AcquireProjectiles(*Batch.Config, Batch.Packets.Num(), Entities);
        if (bSubmitted)
        {
            for (int32 Index = 0; Index < Entities.Num(); ++Index)
            {
                if (!SubmitInput(Entities[Index], Batch.Packets[Index]))
                {
                    bSubmitted = false;
                    break;
                }
            }
        }
        // 整批没有交付成功时 已经取出的实体也要一起归还
        if (!ensureMsgf(bSubmitted, TEXT("无法提交完整 Mass 弹丸出生批次")))
        {
            for (const auto Entity : Entities)
            {
                ReleaseProjectile(Entity);
            }
        }
    }
}

bool UBBBMassSubsystem::AcquireProjectiles(const UMassEntityConfigAsset& Config, const int32 Count,
    TArray<FMassEntityHandle>& Result)
{
    Result.Reset();
    if (Count <= 0)
    {
        return false;
    }

    UMassEntitySubsystem* Entities = GetWorld()->GetSubsystem<UMassEntitySubsystem>();
    if (!Entities)
    {
        return false;
    }
    FMassEntityManager& Manager = Entities->GetMutableEntityManager();
    // 不同配置各用自己的池 复用前仍要确认句柄有效
    TArray<FMassEntityHandle>& Pool = ProjectilePool.FindOrAdd(&Config);
    while (Result.Num() < Count && Pool.Num() > 0)
    {
        const FMassEntityHandle Entity = Pool.Pop(EAllowShrinking::No);
        if (!Manager.IsEntityValid(Entity))
        {
            ProjectileConfigs.Remove(Entity);
            continue;
        }
        ProjectileConfigs.Add(Entity, &Config);
        Result.Add(Entity);
    }

    // 池里能拿多少先拿多少 只为缺少的数量创建实体
    const int32 Need = Count - Result.Num();
    if (Need <= 0)
    {
        return Result.Num() == Count;
    }

    TArray<FMassEntityHandle> Created;
    if (!CreateEntities(Config, Need, FConstStructView(), nullptr, Created))
    {
        return false;
    }
    for (const FMassEntityHandle Entity : Created)
    {
        ProjectileConfigs.Add(Entity, &Config);
        Result.Add(Entity);
    }
    return Result.Num() == Count;
}

void UBBBMassSubsystem::ReleaseProjectile(const FMassEntityHandle Entity)
{
    UMassEntitySubsystem* Entities = GetWorld()->GetSubsystem<UMassEntitySubsystem>();
    if (!Entities || !Entities->GetEntityManager().IsEntityValid(Entity))
    {
        ProjectileConfigs.Remove(Entity);
        return;
    }

    FMassEntityManager& Manager = Entities->GetMutableEntityManager();
    // 回池后实体还存在 清掉上一轮的运动和显示状态 同时撤掉未读的出生输入
    const auto ResetDormant = [&Manager](const FMassEntityHandle Handle)
    {
        if (auto* Motion = Manager.GetFragmentDataPtr<FBBBProjectileMotionFragment>(Handle))
        {
            *Motion = FBBBProjectileMotionFragment{};
        }
        if (auto* Collision = Manager.GetFragmentDataPtr<FBBBProjectileCollisionFragment>(Handle))
        {
            *Collision = FBBBProjectileCollisionFragment{};
        }
        if (auto* Life = Manager.GetFragmentDataPtr<FBBBProjectileLifetimeFragment>(Handle))
        {
            *Life = FBBBProjectileLifetimeFragment{};
        }
        if (auto* Presentation = Manager.GetFragmentDataPtr<FBBBProjectilePresentationFragment>(Handle))
        {
            *Presentation = FBBBProjectilePresentationFragment{};
        }
        if (auto* Velocity = Manager.GetFragmentDataPtr<FMassVelocityFragment>(Handle))
        {
            Velocity->Value = FVector::ZeroVector;
        }
        if (auto* Spawn = Manager.GetFragmentDataPtr<FBBBProjectileSpawnInputFragment>(Handle))
        {
            Spawn->Spawn.bActive = false;
            Spawn->Spawn.Packet = {};
        }
    };

    constexpr int32 MaxPoolPerConfig = 256;
    const UMassEntityConfigAsset* const* ConfigPtr = ProjectileConfigs.Find(Entity);
    const UMassEntityConfigAsset* Config = ConfigPtr != nullptr ? *ConfigPtr : nullptr;
    if (Config == nullptr)
    {
        DestroyEntity(Entity);
        return;
    }

    TArray<FMassEntityHandle>& Pool = ProjectilePool.FindOrAdd(Config);
    if (Pool.Num() >= MaxPoolPerConfig)
    {
        ProjectileConfigs.Remove(Entity);
        DestroyEntity(Entity);
        return;
    }

    if (Manager.IsProcessing())
    {
        ResetDormant(Entity);
        Pool.Add(Entity);
        return;
    }

    ResetDormant(Entity);
    Pool.Add(Entity);
}

void UBBBMassSubsystem::DestroyEntity(const FMassEntityHandle Entity)
{
    ProjectileConfigs.Remove(Entity);
    UMassEntitySubsystem* Entities = GetWorld()->GetSubsystem<UMassEntitySubsystem>();
    if (!Entities || !Entities->GetEntityManager().IsEntityValid(Entity))
    {
        return;
    }
    auto& Manager = Entities->GetMutableEntityManager();
    // 删除会改变 Chunk 里的排列 遍历期间先记下命令 结束后由 Mass 执行
    if (Manager.IsProcessing())
    {
        Manager.Defer().DestroyEntity(Entity);
        return;
    }
    GetWorld()->GetSubsystem<UMassSpawnerSubsystem>()->DestroyEntities(MakeArrayView(&Entity, 1));
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBProjectileSpawnLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterDamageLocalControlPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterDamageTotalsRemoteMessagePacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

bool UBBBMassSubsystem::QueryDamage(FMassEntityHandle Entity, TArray<FBBBMonsterDamageTotals>& Result) const
{
    return UBBBMonsterDamageProcessor::Query(*GetWorld(), Entity, Result);
}

bool UBBBMassSubsystem::QueryMonsterBodyPart(FMassEntityHandle Entity, uint8 Part, FBBBMonsterBodyPartDefinition& Result) const
{
    return UBBBMonsterDamageProcessor::QueryPart(*GetWorld(), Entity, Part, Result);
}

bool UBBBMassSubsystem::QueryMonsterInstanceId(FMassEntityHandle Entity, FGuid& Result) const
{
    return UBBBMonsterNetworkObservationProcessor::QueryIdentity(*GetWorld(), Entity, Result);
}

bool UBBBMassSubsystem::QueryMonsterDestruction(FMassEntityHandle Entity, const FVector& Position,
    const FVector& Direction, const float Strength, FBBBMonsterDestructionContribution& Result) const
{
    return FBBBMonsterDestructionSystem::Query(*GetWorld(), Entity, Position, Direction, Strength, Result);
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterStateAuthorityFactPacket& Packet)
{
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}


void UBBBMassSubsystem::BeginCollisionFrame()
{
    // 只清上轮装过数据的格子 桶里的数组下次还可以继续用
    for (const FIntPoint& Key : ActiveCollisionCellKeys)
    {
        if (auto* Bucket = CollisionCells.Find(Key))
        {
            Bucket->Reset();
        }
    }
    ActiveCollisionCellKeys.Reset();
    if (CollisionCells.Num() > 1024)
    {
        CollisionCells.Reset();
    }
}

bool UBBBMassSubsystem::RouteInput(FMassEntityHandle Entity, const FBBBMonsterSoundLocalControlPacket& Packet)
{
    if (GetWorld()->GetNetMode() == NM_Client)
    {
        return false;
    }
    return WriteInputSlot(*GetWorld(), Entity, Packet);
}

void UBBBMassSubsystem::AddCollisionBody(const FBBBMassCollisionBody& Body)
{
    const FIntPoint Min = CollisionCell(Body.Center - FVector(Body.Radius));
    const FIntPoint Max = CollisionCell(Body.Center + FVector(Body.Radius));
    // 一个形状可能跨过格子边界 所有覆盖到的格子都要能查到它
    for (int32 X = Min.X; X <= Max.X; ++X)
    {
        for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
        {
            const FIntPoint Key(X, Y);
            auto& Bucket = CollisionCells.FindOrAdd(Key);
            if (Bucket.IsEmpty())
            {
                ActiveCollisionCellKeys.Add(Key);
            }
            Bucket.Add(Body);
        }
    }
}

bool UBBBMassSubsystem::TraceEntities(const FVector& Start, const FVector& End, const float Radius,
    TConstArrayView<FMassEntityHandle> Ignored, FMassEntityHandle& HitEntity, float& HitTime,
    FVector& HitPosition, FVector& HitNormal, EPhysicalSurface& HitSurface, uint8& HitPart) const
{
    HitTime = 1.0f;
    HitEntity.Reset();
    HitPosition = End;
    HitNormal = FVector::ZeroVector;
    HitSurface = SurfaceType_Default;
    HitPart = 0;
    const FVector Delta = End - Start;
    const double LengthSquared = Delta.SizeSquared();
    if (LengthSquared <= UE_SMALL_NUMBER)
    {
        return false;
    }

    // 按线段穿过的采样单元查询邻近桶 避免斜向长线段遍历整个包围盒体积
    const int32 Steps = FMath::Max(1, FMath::CeilToInt(FMath::Max(FMath::Abs(Delta.X), FMath::Abs(Delta.Y)) / CollisionCellSize));
    const int32 Expansion = FMath::Max(1, FMath::CeilToInt(Radius / CollisionCellSize));
    FIntPoint Previous = CollisionCell(Start);
    TSet<FMassEntityHandle, DefaultKeyFuncs<FMassEntityHandle>, TInlineSetAllocator<8>> CompoundCandidates;
    for (int32 Step = 0; Step <= Steps; ++Step)
    {
        const FIntPoint Cell = CollisionCell(Start + Delta * (static_cast<double>(Step) / Steps));
        if (Step > 0 && Cell == Previous)
        {
            continue;
        }
        for (int32 X = -Expansion; X <= Expansion; ++X)
        {
            for (int32 Y = -Expansion; Y <= Expansion; ++Y)
            {
                const FIntPoint Key = Cell + FIntPoint(X, Y);
                // 直线采样沿两轴单调前进 当前窗口与先前窗口重复的格子都在前一窗口内
                if (Step > 0 && FMath::Abs(Key.X - Previous.X) <= Expansion && FMath::Abs(Key.Y - Previous.Y) <= Expansion)
                {
                    continue;
                }

                const auto* Bodies = CollisionCells.Find(Key);
                if (Bodies == nullptr)
                {
                    continue;
                }

                for (const FBBBMassCollisionBody& Body : *Bodies)
                {
                    if (Ignored.Contains(Body.Entity))
                    {
                        continue;
                    }

                    const FVector Offset = Start - Body.Center;
                    const double CombinedRadius = Radius + Body.Radius;
                    const double C = Offset.SizeSquared() - CombinedRadius * CombinedRadius;
                    const double B = FVector::DotProduct(Offset, Delta);
                    const double Discriminant = B * B - LengthSquared * C;
                    if (Discriminant < 0.0)
                    {
                        continue;
                    }

                    double Time = C <= 0.0 ? 0.0 : (-B - FMath::Sqrt(Discriminant)) / LengthSquared;
                    FBBBMassCollisionBody Detailed;
                    const FBBBMassCollisionBody* Contact = &Body;
                    if (Body.bCompound)
                    {
                        if (Time < 0.0 || Time > HitTime || CompoundCandidates.Contains(Body.Entity))
                        {
                            continue;
                        }
                        CompoundCandidates.Add(Body.Entity);
                        float DetailedTime = 1.0f;
                        if (!UBBBMonsterCollisionProcessor::TraceCompound(*GetWorld(), Body.Entity, Start, End,
                            Radius, Detailed, DetailedTime))
                        {
                            continue;
                        }
                        Contact = &Detailed;
                        Time = DetailedTime;
                    }
                    if (Time >= 0.0 && Time <= HitTime)
                    {
                        HitTime = Time;
                        HitEntity = Body.Entity;
                        HitNormal = (Start + Delta * Time - Contact->Center).GetSafeNormal();
                        if (HitNormal.IsNearlyZero())
                        {
                            HitNormal = -Delta.GetSafeNormal();
                        }
                        HitPosition = Contact->Center + HitNormal * Contact->Radius;
                        HitSurface = Contact->Surface;
                        HitPart = Contact->Part;
                    }
                }
            }
        }
        Previous = Cell;
    }

    return HitEntity.IsSet();
}

void UBBBMassSubsystem::OverlapEntities(const FVector& Center, const float Radius,
    TArray<FBBBMassCollisionBody>& Results) const
{
    Results.Reset();
    if (Center.ContainsNaN() || !FMath::IsFinite(Radius) || Radius <= 0.0f)
    {
        return;
    }

    const FIntPoint Min = CollisionCell(Center - FVector(Radius));
    const FIntPoint Max = CollisionCell(Center + FVector(Radius));
    TMap<FMassEntityHandle, int32> Indices;
    TSet<FMassEntityHandle> CompoundCandidates;
    for (int32 X = Min.X; X <= Max.X; ++X)
    {
        for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
        {
            const auto* Bodies = CollisionCells.Find(FIntPoint(X, Y));
            if (Bodies == nullptr)
            {
                continue;
            }

            for (const FBBBMassCollisionBody& Body : *Bodies)
            {
                double Distance = FMath::Max(0.0, FVector::Distance(Center, Body.Center) - Body.Radius);
                if (Distance > Radius)
                {
                    continue;
                }

                FBBBMassCollisionBody Detailed;
                const FBBBMassCollisionBody* Contact = &Body;
                if (Body.bCompound)
                {
                    if (CompoundCandidates.Contains(Body.Entity))
                    {
                        continue;
                    }
                    CompoundCandidates.Add(Body.Entity);
                    if (!UBBBMonsterCollisionProcessor::OverlapCompound(*GetWorld(), Body.Entity, Center, Radius, Detailed))
                    {
                        continue;
                    }
                    Contact = &Detailed;
                    Distance = FMath::Max(0.0, FVector::Distance(Center, Contact->Center) - Contact->Radius);
                }

                const int32* Index = Indices.Find(Body.Entity);
                if (Index == nullptr)
                {
                    Indices.Add(Body.Entity, Results.Add(*Contact));
                    continue;
                }

                const auto& Previous = Results[*Index];
                const double PreviousDistance = FMath::Max(0.0, FVector::Distance(Center, Previous.Center) - Previous.Radius);
                if (Distance < PreviousDistance)
                {
                    Results[*Index] = *Contact;
                }
            }
        }
    }
}

FMassEntityHandle UBBBMassSubsystem::CreateEntity(const UMassEntityConfigAsset& Config)
{
    if (!ensureMsgf(!Config.GetConfig().FindTrait(UBBBMonsterTrait::StaticClass(), true),
        TEXT("[BBBMass] 禁止绕过导演与僵尸池网关直接创建僵尸模板 %s"), *Config.GetPathName()))
    {
        return {};
    }
    return CreateMonsterEntityInternal(Config);
}

FMassEntityHandle UBBBMassSubsystem::CreateMonsterEntityInternal(const UMassEntityConfigAsset& Config)
{
    UMassSpawnerSubsystem* Spawner = GetWorld()->GetSubsystem<UMassSpawnerSubsystem>();
    if (!ensureMsgf(IsInGameThread() && Spawner != nullptr, TEXT("Mass 创建需要游戏线程与生成子系统")))
    {
        return {};
    }

    // 调度期间禁止直接改变实体结构 调用方必须在安全阶段完成创建
    if (!ensureMsgf(!Spawner->GetEntityManagerChecked().IsProcessing(), TEXT("Mass 创建不能发生在查询执行期间")))
    {
        return {};
    }

    const FMassEntityTemplate& Template = Config.GetOrCreateEntityTemplate(*GetWorld());
    if (!ensureMsgf(Template.IsValid(), TEXT("Mass 实体模板无效 %s"), *Config.GetPathName()))
    {
        return {};
    }

    TArray<FMassEntityHandle> Entities;
    auto Creation = Spawner->SpawnEntities(Template, 1, Entities);
    if (!ensureMsgf(Creation.IsValid() && Entities.Num() == 1, TEXT("Mass 创建未返回唯一实体")))
    {
        return {};
    }

    return Entities[0];
}
