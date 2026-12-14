#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Behavior/BBBMonsterBehaviorProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Spawn/BBBMonsterVariationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterTraversalFragment.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"

#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehavior.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehaviorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterNavigationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterCombatFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterTargetFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterDeathFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterDamageFragment.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "MassMovementFragments.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterGroundFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMobilityFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpecialDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Perception/BBBMonsterPerceptionProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterSpecialFragment.h"
#include "HAL/IConsoleManager.h"

namespace
{
    TAutoConsoleVariable<float> MonsterBehaviorDormantDistance(TEXT("bbb.Monster.Logic.DormantDistance"), 7500.0f,
        TEXT("远离全部存活玩家超过该距离(cm)且无目标的闲置/游荡僵尸进入休眠待机，<=0 关闭"), ECVF_Default);
}

UBBBMonsterBehaviorProcessor::UBBBMonsterBehaviorProcessor()
    : MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Decision;
    ExecutionOrder.ExecuteAfter.Add(TEXT("BBBMonsterDamageProcessor"));
    bRequiresGameThreadExecution = true;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::AllNetModes);
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterPerceptionProcessor::StaticClass()->GetFName());
}

void UBBBMonsterBehaviorProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    MonsterQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterHealthFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterNavigationFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterTraversalFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterGroundFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterMobilityFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterTargetFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterDamageFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterDeathFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterCombatFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterBehaviorFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterSpecialFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddRequirement<FBBBMonsterVariationFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
    MonsterQuery.AddSubsystemRequirement<UBBBMonsterFrameSnapshotSubsystem>(EMassFragmentAccess::ReadOnly);
}

void UBBBMonsterBehaviorProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    UWorld* World = Context.GetWorld();
    FBBBMonsterProfileScope ProfileScope(World, EBBBMonsterProfileSlot::Behavior);

    if (!ensureMsgf(World != nullptr, TEXT("[UBBBM]Monster state requires a valid world")))
    {
        return;
    }

    const float WorldTime = World->GetTimeSeconds();
    const bool bRemote = World->GetNetMode() == NM_Client;

    struct FBehaviorSettings
    {
        TArray<float> AttackWindup;
        TArray<float> AttackRecovery;
        TArray<float> CrawlAttackWindup;
        TArray<float> CrawlAttackRecovery;
        float InvestigationAlertDuration;
        float CrawlTransitionDuration;
        float AttackCooldownVariation;
        bool bIsStalker = false;
        float FrenzyCooldownScale = 1.0f;
    };
    using FDefinitionKey = TWeakObjectPtr<UBBBMonsterDefinition>;
    using FActorKey = TWeakObjectPtr<AActor>;
    TMap<FDefinitionKey, TOptional<FBehaviorSettings>, FDefaultSetAllocator,
        TWeakObjectPtrMapKeyFuncs<FDefinitionKey, TOptional<FBehaviorSettings>>> SettingsByDefinition;
    TMap<FActorKey, bool, FDefaultSetAllocator, TWeakObjectPtrMapKeyFuncs<FActorKey, bool>> DamageableActors;
    // 先按配置和目标缓存行为需要的数据 多只小怪盯着同一角色时只查一次
    MonsterQuery.ForEachEntityChunk(Context, [&SettingsByDefinition, &DamageableActors, bRemote](FMassExecutionContext& Chunk)
    {
        const auto Networks = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Targets = Chunk.GetFragmentView<FBBBMonsterTargetFragment>();
        const auto Combats = Chunk.GetFragmentView<FBBBMonsterCombatFragment>();
        const auto States = Chunk.GetFragmentView<FBBBMonsterBehaviorFragment>();
        const auto CacheDamageability = [&DamageableActors](const TWeakObjectPtr<AActor>& Weak)
        {
            if (!DamageableActors.Contains(Weak))
            {
                const auto* Actor = Weak.Get();
                DamageableActors.Add(Weak, Actor && Actor->CanBeDamaged());
            }
        };

        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            const auto& Key = Networks[Index].Definition;
            if (!SettingsByDefinition.Contains(Key))
            {
                auto& Settings = SettingsByDefinition.Add(Key);
                if (const auto* Definition = Key.Get())
                {
                    const bool bStalker = Definition->Special && Definition->Special->Kind == EBBBMonsterSpecialKind::Stalker;
                    const float FrenzyScale = bStalker ? Definition->Special->FrenzyCooldownScale : 1.0f;
                    Settings.Emplace(FBehaviorSettings{Definition->AttackWindup, Definition->AttackRecovery,
                        Definition->CrawlAttackWindup, Definition->CrawlAttackRecovery, Definition->InvestigationAlertDuration,
                        Definition->CrawlTransitionDuration, Definition->AttackCooldownVariation, bStalker, FrenzyScale});
                }
            }
            if (!bRemote && Targets[Index].bTargetVisible)
            {
                CacheDamageability(Targets[Index].TargetActor);
            }
            if (!bRemote && States[Index].State == EBBBMonsterBehavior::Attack)
            {
                CacheDamageability(Combats[Index].AttackTarget);
            }
        }
    });

    const auto& ReadSettings = SettingsByDefinition;
    const auto& ReadDamageable = DamageableActors;
    auto* SnapshotSubsystem = World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>();
    auto* Prof = UBBBMonsterFrameSnapshotSubsystem::IsProfilingEnabled() ? SnapshotSubsystem : nullptr;
    TArray<FVector, TInlineAllocator<16>> EmptyPlayers;
    const TArray<FVector, TInlineAllocator<16>>& ReadPlayers = (SnapshotSubsystem && SnapshotSubsystem->GetSnapshot().bValid)
        ? SnapshotSubsystem->GetSnapshot().PlayerLocations : EmptyPlayers;
    const float DormantDist = MonsterBehaviorDormantDistance.GetValueOnGameThread();
    const double DormantEnterDistSq = DormantDist > 0.0f ? FMath::Square(static_cast<double>(DormantDist)) : 0.0;
    const double DormantExitDistSq = DormantDist > 0.0f ? FMath::Square(static_cast<double>(DormantDist + 1000.0f)) : 0.0;
    // 各块共用上面收集的目标信息 分别更新自己这一批小怪的行为
    MonsterQuery.ParallelForEachEntityChunk(Context, [WorldTime, bRemote, Prof, DormantEnterDistSq, DormantExitDistSq, &ReadPlayers, &ReadSettings, &ReadDamageable](FMassExecutionContext& ChunkContext)
    {
        const auto Transforms = ChunkContext.GetFragmentView<FTransformFragment>();
        const auto Healths = ChunkContext.GetFragmentView<FBBBMonsterHealthFragment>();
        const auto Velocities = ChunkContext.GetFragmentView<FMassVelocityFragment>();
        const auto Traversals = ChunkContext.GetFragmentView<FBBBMonsterTraversalFragment>();
        const auto Navigation = ChunkContext.GetFragmentView<FBBBMonsterNavigationFragment>();
        const auto Grounds = ChunkContext.GetFragmentView<FBBBMonsterGroundFragment>();
        const auto Mobility = ChunkContext.GetFragmentView<FBBBMonsterMobilityFragment>();
        const auto Network = ChunkContext.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Targets = ChunkContext.GetFragmentView<FBBBMonsterTargetFragment>();
        auto DamageEvents = ChunkContext.GetMutableFragmentView<FBBBMonsterDamageFragment>();
        auto DeathEvents = ChunkContext.GetMutableFragmentView<FBBBMonsterDeathFragment>();
        auto Combats = ChunkContext.GetMutableFragmentView<FBBBMonsterCombatFragment>();
        auto States = ChunkContext.GetMutableFragmentView<FBBBMonsterBehaviorFragment>();

        for (int32 Index = 0; Index < ChunkContext.GetNumEntities(); ++Index)
        {
            FBBBMonsterBehaviorFragment& State = States[Index];
            FBBBMonsterCombatFragment& Combat = Combats[Index];
            FBBBMonsterDamageFragment& DamageEvent = DamageEvents[Index];
            const FBBBMonsterHealthFragment& Health = Healths[Index];

            const auto& CachedSettings = ReadSettings.FindChecked(Network[Index].Definition);
            const auto* Settings = CachedSettings.IsSet() ? &CachedSettings.GetValue() : nullptr;
            const auto EnterState = [&State, Settings, &Targets, Index, WorldTime](const EBBBMonsterBehavior NewState, const bool bRestart = false)
            {
                if (State.State != NewState || bRestart)
                {
                    State.State = NewState;
                    State.StateEnteredTime = WorldTime;
                    ++State.ActionId;
                    State.StateEndsAtTime = 0.0f;
                    if (NewState == EBBBMonsterBehavior::Idle)
                    {
                        State.StateEndsAtTime = WorldTime + State.Random.FRandRange(State.IdleDurationMin, State.IdleDurationMax);
                    }
                    if (NewState == EBBBMonsterBehavior::Patrol)
                    {
                        State.StateEndsAtTime = WorldTime + State.Random.FRandRange(State.PatrolDurationMin, State.PatrolDurationMax);
                    }
                    if (NewState == EBBBMonsterBehavior::Alert)
                    {
                        const float BaseDuration = Settings && !Targets[Index].bHasTarget ? Settings->InvestigationAlertDuration : State.AlertDuration;
                        // 给每只小怪不同的警觉时长 避免一群同时停下又同时转身
                        State.StateEndsAtTime = WorldTime + BaseDuration * State.Random.FRandRange(0.65f, 1.45f);
                    }
                }
            };

            if (!bRemote && State.StateEndsAtTime < 0.0f)
            {
                const FMassEntityHandle Entity = ChunkContext.GetEntity(Index);
                State.Random.Initialize(static_cast<int32>(HashCombine(GetTypeHash(Entity.Index), GetTypeHash(Entity.SerialNumber))));
                EnterState(EBBBMonsterBehavior::Idle, true);
            }

            // 生命处理器已经算完血量 这里只根据结果切换行为
            if (State.State == EBBBMonsterBehavior::Dead || Health.CurrentHealth <= 0.0f)
            {
                // 第一次进入死亡时记下回收时间 后面的帧不能重新开始计时
                if (DeathEvents[Index].DestroyAtTime <= 0.0f)
                {
                    EnterState(EBBBMonsterBehavior::Dead);
                    if (bRemote && Network[Index].bHasDeathTime)
                    {
                        State.StateEnteredTime = FMath::Min(WorldTime, Network[Index].DeathStartedAt);
                    }
                    DeathEvents[Index].InitialVelocity = Velocities[Index].Value.GetClampedToMaxSize(650.0f);
                    DeathEvents[Index].DestroyAtTime = FMath::Max(WorldTime, State.StateEnteredTime + Health.CorpseLifetime);
                    if (Prof)
                    {
                        Prof->RecordCombatTurnover(-1, 1, 0, -1);
                    }
                    UE_LOG(LogTemp, Log, TEXT("[UBBBM]Monster dead Entity=%d DestroyAt=%.3f"), ChunkContext.GetEntity(Index).Index, DeathEvents[Index].DestroyAtTime);
                }

                Combat.AttackTarget.Reset();
                Combat.bHitAttempted = true;
                Combat.bAttackFinished = true;
                DamageEvent.bReceivedDamage = false;
                continue;
            }

            if (DamageEvent.bReceivedDamage)
            {
                DamageEvent.bReceivedDamage = false;
            }

            if (bRemote)
            {
                continue;
            }

            if (Mobility[Index].IsShocked(WorldTime))
            {
                Combat.AttackTarget.Reset();
                Combat.bHitAttempted = true;
                Combat.bAttackFinished = true;
                EnterState(EBBBMonsterBehavior::Idle);
                continue;
            }

            const auto Specials = ChunkContext.GetFragmentView<FBBBMonsterSpecialFragment>();
            if (!Specials.IsEmpty() && Specials[Index].Fact.HoldsMovement())
            {
                continue;
            }
            if (!Specials.IsEmpty() && Specials[Index].Fact.Phase == 5)
            {
                const bool bCloseEnoughToStrike = Targets[Index].bHasTarget
                    && FVector::DistSquared(Transforms[Index].GetTransform().GetLocation(), Targets[Index].TargetLocation)
                        <= FMath::Square(Combat.AttackRange * 1.35f);
                if (!bCloseEnoughToStrike)
                {
                    continue;
                }
            }

            if (State.State == EBBBMonsterBehavior::Attack &&
                (Mobility[Index].IsStaggering(WorldTime) || WorldTime < Mobility[Index].HitStopEndsAt))
            {
                Combat.AttackTarget.Reset();
                Combat.bHitAttempted = true;
                Combat.bAttackFinished = true;
                EnterState(EBBBMonsterBehavior::Chase);
                continue;
            }

            if (Traversals[Index].Fact.Kind != 0
                || (Navigation[Index].TraversalPoly != 0
                    && FVector::DistSquared2D(Transforms[Index].GetTransform().GetLocation(), Navigation[Index].TraversalEntry) < FMath::Square(90.0f)))
            {
                Combat.AttackTarget.Reset();
                Combat.bHitAttempted = true;
                Combat.bAttackFinished = true;
                EnterState(EBBBMonsterBehavior::Chase);
                continue;
            }

            if (Mobility[Index].bCrawling && Settings && WorldTime < Mobility[Index].CrawlStartedAt + Settings->CrawlTransitionDuration)
            {
                Combat.AttackTarget.Reset();
                Combat.bHitAttempted = true;
                Combat.bAttackFinished = true;
                EnterState(EBBBMonsterBehavior::Chase);
                continue;
            }

            const bool bTrulyAirborne = !Grounds[Index].bGrounded
                && (Grounds[Index].UnsupportedSince < 0.0f || WorldTime - Grounds[Index].UnsupportedSince >= 0.15f);
            if (State.State == EBBBMonsterBehavior::Attack && bTrulyAirborne)
            {
                Combat.AttackTarget.Reset();
                Combat.bHitAttempted = true;
                Combat.bAttackFinished = true;
            }

            if (State.State == EBBBMonsterBehavior::Attack &&
                !ReadDamageable.FindRef(Combat.AttackTarget))
            {
                Combat.AttackTarget.Reset();
                Combat.bHitAttempted = true;
                Combat.bAttackFinished = true;
            }

            // 战斗处理器先完成唯一命中判定 下一帧才允许结束攻击 防止长帧漏判
            if (State.State == EBBBMonsterBehavior::Attack && !Combat.bAttackFinished)
            {
                continue;
            }

            const FBBBMonsterTargetFragment& Target = Targets[Index];

            if (!Target.bHasTarget)
            {
                if (State.bHadTarget)
                {
                    State.bHadTarget = false;
                    // 失去目标后让不同个体分别游荡 警觉或原地等待
                    const float Roll = State.Random.FRand();
                    if (Roll < 0.40f)
                    {
                        EnterState(EBBBMonsterBehavior::Patrol, true);
                    }
                    else if (Roll < 0.65f)
                    {
                        EnterState(EBBBMonsterBehavior::Idle, true);
                    }
                    else
                    {
                        EnterState(EBBBMonsterBehavior::Alert, true);
                    }
                    continue;
                }
                if (State.State == EBBBMonsterBehavior::Alert && WorldTime < State.StateEndsAtTime)
                {
                    continue;
                }
                double NearestPlayerDistSq = 0.0;
                if (DormantEnterDistSq > 0.0 && !ReadPlayers.IsEmpty())
                {
                    NearestPlayerDistSq = TNumericLimits<double>::Max();
                    const FVector Location = Transforms[Index].GetTransform().GetLocation();
                    for (const FVector& PlayerLoc : ReadPlayers)
                    {
                        NearestPlayerDistSq = FMath::Min(NearestPlayerDistSq, FVector::DistSquared(Location, PlayerLoc));
                    }
                }
                if (State.State == EBBBMonsterBehavior::Patrol)
                {
                    const bool bDormantStop = DormantExitDistSq > 0.0 && NearestPlayerDistSq > DormantExitDistSq;
                    if (bDormantStop || WorldTime >= State.StateEndsAtTime ||
                        (Navigation[Index].ActionId == State.ActionId && Navigation[Index].bReachedDestination))
                    {
                        EnterState(EBBBMonsterBehavior::Idle);
                    }
                    continue;
                }
                if (State.State == EBBBMonsterBehavior::Idle)
                {
                    if (WorldTime >= State.StateEndsAtTime)
                    {
                        if (DormantEnterDistSq > 0.0 && NearestPlayerDistSq > DormantEnterDistSq)
                        {
                            // 离所有玩家都很远又没有目标时先待机 不为游荡单独找路
                            State.StateEndsAtTime = WorldTime + State.Random.FRandRange(State.IdleDurationMin, State.IdleDurationMax);
                        }
                        else
                        {
                            EnterState(EBBBMonsterBehavior::Patrol);
                        }
                    }
                    continue;
                }
                EnterState(EBBBMonsterBehavior::Idle);
                continue;
            }

            if (!State.bHadTarget)
            {
                State.bHadTarget = true;
                if (!Target.bIsInitialTarget)
                {
                    EnterState(EBBBMonsterBehavior::Alert, true);
                    continue;
                }

                EnterState(EBBBMonsterBehavior::Chase);
                continue;
            }
            if (State.State == EBBBMonsterBehavior::Alert && WorldTime < State.StateEndsAtTime)
            {
                continue;
            }

            const bool bInRange = FVector::DistSquared(Transforms[Index].GetTransform().GetLocation(), Target.TargetLocation) <= FMath::Square(Combat.AttackRange * 1.20f);
            const FVector AttackDirection = (Target.TargetLocation - Transforms[Index].GetTransform().GetLocation()).GetSafeNormal2D();
            const bool bFacingTarget = AttackDirection.IsNearlyZero() || FVector::DotProduct(
                Transforms[Index].GetTransform().GetRotation().GetForwardVector().GetSafeNormal2D(), AttackDirection) >= 0.35f;

            if (Settings && Target.bTargetVisible && ReadDamageable.FindRef(Target.TargetActor) &&
                Grounds[Index].bGrounded && bInRange && bFacingTarget && Mobility[Index].AttackRatio > 0.0f
                && WorldTime >= Combat.NextAttackTime && WorldTime >= Mobility[Index].HitStopEndsAt
                && !Mobility[Index].IsStaggering(WorldTime))
            {
                EnterState(EBBBMonsterBehavior::Attack, true);
                ++Combat.AttackId;
                if (Prof)
                {
                    Prof->RecordAttackEvent(true, false, false, false, false);
                }
                const auto Variations = ChunkContext.GetFragmentView<FBBBMonsterVariationFragment>();
                const bool bCrawling = Mobility[Index].bCrawling;
                const FVector2D Timing = UBBBMonsterDefinition::SelectAttackTiming(
                    bCrawling ? Settings->CrawlAttackWindup : Settings->AttackWindup,
                    bCrawling ? Settings->CrawlAttackRecovery : Settings->AttackRecovery,
                    Variations.IsEmpty() ? 0 : Variations[Index].Seed, State.ActionId);
                const bool bStalkerFrenzy = Settings && Settings->bIsStalker
                    && !Specials.IsEmpty() && Specials[Index].Fact.Phase == 6;
                const float FrenzyScale = bStalkerFrenzy ? FMath::Clamp(Settings->FrenzyCooldownScale, 0.25f, 1.0f) : 1.0f;
                Combat.AttackWindup = bStalkerFrenzy ? FMath::Max(Timing.X * 0.7f, 0.12f) : Timing.X;
                Combat.AttackRecovery = bStalkerFrenzy ? FMath::Max(Timing.Y * FrenzyScale, 0.14f) : Timing.Y;
                Combat.AttackTarget = Target.TargetActor;
                Combat.bHitAttempted = false;
                Combat.bAttackFinished = false;
                FRandomStream Rhythm(static_cast<int32>(HashCombine(GetTypeHash(Network[Index].InstanceId), Combat.AttackId)));
                const float Spread = Settings ? Settings->AttackCooldownVariation : 0.0f;
                const float BaseCooldown = bStalkerFrenzy ? Combat.AttackCooldown * FrenzyScale : Combat.AttackCooldown;
                const float Cooldown = BaseCooldown * Rhythm.FRandRange(1.0f - Spread, 1.0f + Spread);
                Combat.NextAttackTime = WorldTime + FMath::Max(Cooldown, Combat.AttackWindup + Combat.AttackRecovery);
                UE_LOG(LogTemp, Verbose, TEXT("[UBBBM]Attack begin Entity=%d AttackId=%u"), ChunkContext.GetEntity(Index).Index, Combat.AttackId);
                continue;
            }

            EnterState(EBBBMonsterBehavior::Chase);
        }
    });
}
