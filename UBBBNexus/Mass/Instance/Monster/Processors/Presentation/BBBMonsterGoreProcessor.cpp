#include "BBBMonsterGoreProcessor.h"
#include "BBBMonsterDestructionSystem.h"
#include "BBBMonsterDismembermentSystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterDamageFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"

#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterGoreFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/HitReaction/BBBMonsterHitReactionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterInitializationPendingTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Health/BBBMonsterDamageProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Network/BBBMonsterNetworkObservationProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterGorePresentationComponent.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterPresentationActor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"
#include "MassActorSubsystem.h"
#include "MassExecutionContext.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace
{
    TAutoConsoleVariable<int32> MaxDismemberPerFrame(TEXT("bbb.Monster.Gore.MaxDismemberPerFrame"), 8,
        TEXT("单帧主线程断肢解析数量上限 抑制 AOE 爆炸同时命中大量僵尸的瞬时尖峰"), ECVF_Default);
}

UBBBMonsterGoreProcessor::UBBBMonsterGoreProcessor() : Query(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    bRequiresGameThreadExecution = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::AllNetModes);
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Damage;
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterDamageProcessor::StaticClass()->GetFName());
    ExecutionOrder.ExecuteBefore.Add(UBBBMonsterNetworkObservationProcessor::StaticClass()->GetFName());
}

void UBBBMonsterGoreProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>&)
{
    Query.AddRequirement<FBBBMonsterGoreFragment>(EMassFragmentAccess::ReadWrite);
    Query.AddRequirement<FBBBMonsterHealthFragment>(EMassFragmentAccess::ReadOnly);
    Query.AddRequirement<FBBBMonsterDamageFragment>(EMassFragmentAccess::ReadOnly);
    Query.AddRequirement<FBBBMonsterHitReactionFragment>(EMassFragmentAccess::ReadOnly);
    Query.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    Query.AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadOnly);
    Query.AddTagRequirement<FBBBMonsterInitializationPendingTag>(EMassFragmentPresence::None);
}

void UBBBMonsterGoreProcessor::Execute(FMassEntityManager&, FMassExecutionContext& Context)
{
    FBBBMonsterProfileScope ProfileScope(Context.GetWorld(), EBBBMonsterProfileSlot::Gore);
    const bool bAuthority = Context.GetWorld()->GetNetMode() != NM_Client;
    using FDefinitionKey = TWeakObjectPtr<UBBBMonsterDefinition>;
    TSet<FDefinitionKey, TWeakObjectPtrSetKeyFuncs<FDefinitionKey>> GoreDefinitions;
    // 先收集配置了受伤表现的小怪类型 后面并行计算时只查这份表
    Query.ForEachEntityChunk(Context, [&GoreDefinitions](FMassExecutionContext& Chunk)
    {
        for (const auto& Network : Chunk.GetFragmentView<FBBBMonsterNetworkFragment>())
        {
            const auto* Definition = Network.Definition.Get();
            if (Definition && Definition->Presentation && Definition->Presentation->Gore)
            {
                GoreDefinitions.Add(Network.Definition);
            }
        }
    });

    const auto& ReadDefinitions = GoreDefinitions;
    // 这一步只根据累计数据算显示结果 真正读取骨骼姿势要回到游戏线程
    Query.ParallelForEachEntityChunk(Context, [&ReadDefinitions](FMassExecutionContext& Chunk)
    {
        auto Results = Chunk.GetMutableFragmentView<FBBBMonsterGoreFragment>();
        const auto Damage = Chunk.GetFragmentView<FBBBMonsterDamageFragment>();
        const auto Networks = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            if (ReadDefinitions.Contains(Networks[Index].Definition))
            {
                FBBBMonsterDestructionSystem::Resolve(Damage[Index], Results[Index]);
            }
        }
    });

    if (!bAuthority)
    {
        return;
    }

    int32 DismemberBudget = FMath::Max(1, MaxDismemberPerFrame.GetValueOnGameThread());
    Query.ForEachEntityChunk(Context, [&ReadDefinitions, &DismemberBudget](FMassExecutionContext& Chunk)
    {
        if (DismemberBudget <= 0)
        {
            return;
        }
        auto Results = Chunk.GetMutableFragmentView<FBBBMonsterGoreFragment>();
        const auto Health = Chunk.GetFragmentView<FBBBMonsterHealthFragment>();
        const auto Hits = Chunk.GetFragmentView<FBBBMonsterHitReactionFragment>();
        const auto Networks = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Actors = Chunk.GetFragmentView<FMassActorFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities() && DismemberBudget > 0; ++Index)
        {
            // 断点解析需要当前骨骼姿势 因此只在游戏线程访问身体
            const uint8 Destroyed = Health[Index].DestroyedParts;
            if ((Destroyed & 0x3e) == 0 || !ReadDefinitions.Contains(Networks[Index].Definition))
            {
                continue;
            }
            // 只有新变化需要选断点时才占用本帧的处理名额
            bool bNeedsResolve = false;
            const auto& GoreFact = Results[Index];
            const uint32 HitSerial = Hits[Index].Serial;
            for (int32 Slot = 0; Slot < 5; ++Slot)
            {
                if ((Destroyed & (1u << (Slot + 1))) != 0
                    && (GoreFact.DismembermentPresets[Slot] == 0
                        || (HitSerial != 0 && GoreFact.DismembermentHitSerials[Slot] != HitSerial)))
                {
                    bNeedsResolve = true;
                    break;
                }
            }
            if (!bNeedsResolve)
            {
                continue;
            }
            const auto* Definition = Networks[Index].Definition.Get();
            const auto* PresentationActor = Cast<ABBBMonsterPresentationActor>(Actors[Index].Get());
            USkeletalMeshComponent* Mesh = PresentationActor ? PresentationActor->GetMonsterMesh() : nullptr;
            FBBBMonsterDismembermentSystem::Resolve(Results[Index], *Definition->Presentation->Gore,
                Destroyed, Hits[Index], Mesh);
            --DismemberBudget;
        }
    });
}
