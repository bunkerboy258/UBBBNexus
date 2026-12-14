#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Health/BBBMonsterLifecycleProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"

#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehavior.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehaviorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterDeathFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "MassExecutionContext.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterGroundFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Presentation/BBBMonsterPresentationProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"
#include "HAL/IConsoleManager.h"

namespace
{
    TAutoConsoleVariable<int32> UnsupportedRetireThreshold(TEXT("bbb.Monster.UnsupportedRetireThreshold"), 320,
        TEXT("超过此实体数时才允许回收长期失去支撑且仍下落的活体"), ECVF_Default);
    TAutoConsoleVariable<int32> MaxHostCorpsesCVar(TEXT("bbb.Monster.Host.MaxCorpses"), 48,
        TEXT("联机房主/服务器全局尸体池硬上限 超出后优先回收最远最老尸体"), ECVF_Default);
    TAutoConsoleVariable<int32> MaxStandaloneCorpsesCVar(TEXT("bbb.Monster.Standalone.MaxCorpses"), 64,
        TEXT("单机模式全局尸体池硬上限 超出后优先回收最远最老尸体"), ECVF_Default);
    TAutoConsoleVariable<float> MinCorpseAgeSecondsCVar(TEXT("bbb.Monster.MinCorpseAgeSeconds"), 2.5f,
        TEXT("尸体触发超额提前回收前的最短保留秒数 保障死亡动画与布娃娃演出"), ECVF_Default);
}

UBBBMonsterLifecycleProcessor::UBBBMonsterLifecycleProcessor()
    : MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Lifetime;
    bRequiresGameThreadExecution = true;
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterPresentationProcessor::StaticClass()->GetFName());
    ExecutionOrder.ExecuteAfter.Add(BBBMassProcessingGroups::Network);
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::AllNetModes);
}

void UBBBMonsterLifecycleProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    MonsterQuery.AddRequirement<FBBBMonsterDeathFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterBehaviorFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterGroundFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterHealthFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
}

void UBBBMonsterLifecycleProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    // 获取生命周期处理使用的世界时间
    UWorld* World = Context.GetWorld();
    FBBBMonsterProfileScope ProfileScope(World, EBBBMonsterProfileSlot::Lifecycle);

    if (!ensureMsgf(World != nullptr, TEXT("[UBBBM]Monster lifecycle requires a valid world")))
    {
        return;
    }

    const float WorldTime = World->GetTimeSeconds();
    const bool bStandalone = World->GetNetMode() == NM_Standalone;
    const bool bHost = World->GetNetMode() != NM_Client;
    const float KillZ = World->GetWorldSettings() ? World->GetWorldSettings()->KillZ : -HALF_WORLD_MAX;
    const int32 MaxCorpses = FMath::Max(8, bStandalone
        ? MaxStandaloneCorpsesCVar.GetValueOnGameThread()
        : MaxHostCorpsesCVar.GetValueOnGameThread());
    const float MinCorpseAge = FMath::Max(0.5f, MinCorpseAgeSecondsCVar.GetValueOnGameThread());
    const auto* SnapshotSubsystem = World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>();
    const TArray<FVector, TInlineAllocator<16>> EmptyPlayers;
    const auto& PlayerLocations = (SnapshotSubsystem && SnapshotSubsystem->GetSnapshot().bValid)
        ? SnapshotSubsystem->GetSnapshot().PlayerLocations : EmptyPlayers;

    struct FRetirableCorpse
    {
        FMassEntityHandle Entity;
        float Age = 0.0f;
        double NearestPlayerDistSq = 0.0;
    };
    int32 ActiveCorpseCount = 0;
    int32 UnsupportedRetireBudget = bHost ? FMath::Max(0, MonsterQuery.GetNumMatchingEntities()
        - FMath::Max(1, UnsupportedRetireThreshold.GetValueOnGameThread())) : 0;
    TArray<FRetirableCorpse> RetirableCorpses;
    if (bHost)
    {
        RetirableCorpses.Reserve(128);
    }

    // 维护受伤硬直恢复和死亡实体延迟回收
    MonsterQuery.ForEachEntityChunk(Context,
        [WorldTime, bStandalone, bHost, KillZ, MinCorpseAge, &PlayerLocations, &ActiveCorpseCount, &RetirableCorpses, &UnsupportedRetireBudget](FMassExecutionContext& ChunkContext)
    {
        TConstArrayView<FBBBMonsterDeathFragment> DeathEvents = ChunkContext.GetFragmentView<FBBBMonsterDeathFragment>();
        TConstArrayView<FBBBMonsterBehaviorFragment> States = ChunkContext.GetFragmentView<FBBBMonsterBehaviorFragment>();
        const auto Network = ChunkContext.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Transforms = ChunkContext.GetFragmentView<FTransformFragment>();
        const auto Velocities = ChunkContext.GetFragmentView<FMassVelocityFragment>();
        const auto Grounds = ChunkContext.GetFragmentView<FBBBMonsterGroundFragment>();
        const auto Health = ChunkContext.GetFragmentView<FBBBMonsterHealthFragment>();

        for (int32 Index = 0; Index < ChunkContext.GetNumEntities(); ++Index)
        {
            const FBBBMonsterDeathFragment& DeathEvent = DeathEvents[Index];
            const FBBBMonsterBehaviorFragment& State = States[Index];

            const auto* Definition = Network[Index].Definition.Get();
            const FVector Location = Transforms[Index].GetTransform().GetLocation();
            const bool bOutOfWorld = Location.Z < KillZ;
            const bool bUnsupported = UnsupportedRetireBudget > 0 && Definition && !Grounds[Index].bGrounded && Grounds[Index].UnsupportedSince >= 0.0f
                && WorldTime - Grounds[Index].UnsupportedSince >= Definition->UnsupportedLifetime
                && Velocities[Index].Value.Z < 0.0f;
            if (bHost && Health[Index].CurrentHealth > 0.0f && (bOutOfWorld || bUnsupported))
            {
                UnsupportedRetireBudget = FMath::Max(0, UnsupportedRetireBudget - 1);
                /** 异常离场不是战斗死亡 不伪造任何玩家伤害贡献 */
                UE_LOG(LogTemp, Warning, TEXT("[BBBMonsterRetire] Entity=%d Reason=%s"),
                    ChunkContext.GetEntity(Index).Index, bOutOfWorld ? TEXT("越过世界下界") : TEXT("持续失去支撑"));
                ChunkContext.Defer().DestroyEntity(ChunkContext.GetEntity(Index));
                continue;
            }

            if (bHost && State.State == EBBBMonsterBehavior::Dead && DeathEvent.DestroyAtTime >= 0.0f)
            {
                // 联机时除了等尸体保留时间结束 还要确认伤害结果已经交给网络层
                const bool bReadyForNetwork = bStandalone || Network[Index].bDamageSubmitted;
                if (WorldTime >= DeathEvent.DestroyAtTime && bReadyForNetwork)
                {
                    // 使用延迟命令安全销毁当前遍历中的实体
                    ChunkContext.Defer().DestroyEntity(ChunkContext.GetEntity(Index));
                    continue;
                }
                ++ActiveCorpseCount;
                const float CorpseAge = WorldTime - State.StateEnteredTime;
                if (bReadyForNetwork && CorpseAge >= MinCorpseAge)
                {
                    double NearestDistSq = TNumericLimits<double>::Max();
                    for (const FVector& PlayerLoc : PlayerLocations)
                    {
                        NearestDistSq = FMath::Min(NearestDistSq, FVector::DistSquared(Location, PlayerLoc));
                    }
                    RetirableCorpses.Add({ChunkContext.GetEntity(Index), CorpseAge, NearestDistSq});
                }
            }
        }
    });

    // 全局尸体池硬上限：超额时按“12m 外优先 + 最老优先”平滑淘汰（单帧上限 32 只）
    if (bHost && ActiveCorpseCount > MaxCorpses && !RetirableCorpses.IsEmpty())
    {
        constexpr double CloseCorpseDistSq = FMath::Square(1200.0);
        RetirableCorpses.Sort([](const FRetirableCorpse& A, const FRetirableCorpse& B)
        {
            const bool bAFar = A.NearestPlayerDistSq > CloseCorpseDistSq;
            const bool bBFar = B.NearestPlayerDistSq > CloseCorpseDistSq;
            if (bAFar != bBFar)
            {
                return bAFar;
            }
            return A.Age > B.Age;
        });
        const int32 RetireCount = FMath::Min3(ActiveCorpseCount - MaxCorpses, RetirableCorpses.Num(), 32);
        for (int32 Index = 0; Index < RetireCount; ++Index)
        {
            Context.Defer().DestroyEntity(RetirableCorpses[Index].Entity);
        }
    }
}
