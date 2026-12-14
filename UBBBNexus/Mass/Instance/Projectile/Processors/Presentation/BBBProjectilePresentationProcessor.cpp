#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Processors/Presentation/BBBProjectilePresentationProcessor.h"

#include "MassExecutionContext.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Presentation/BBBProjectilePresentationSubsystem.h"
#include "MassCommonFragments.h"
#include "MassSimulationSubsystem.h"
#include "MassProcessingPhaseManager.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/App.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Movement/BBBProjectileMotionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Presentation/BBBProjectilePresentationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Lifetime/BBBProjectileLifetimeFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Presentation/BBBProjectilePresentation.h"
UBBBProjectilePresentationProcessor::UBBBProjectilePresentationProcessor()
    : EntityQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    bRequiresGameThreadExecution = true;
    ProcessingPhase = EMassProcessingPhase::FrameEnd;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::AllNetModes);
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Presentation;
    ExecutionOrder.ExecuteAfter.Add(BBBMassProcessingGroups::Collision);
}

void UBBBProjectilePresentationProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>&)
{
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FBBBProjectileMotionFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FBBBProjectilePresentationFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FBBBProjectileLifetimeFragment>(EMassFragmentAccess::ReadOnly);
}

void UBBBProjectilePresentationProcessor::Execute(FMassEntityManager&, FMassExecutionContext& Context)
{
    UWorld* World = Context.GetWorld();
    if (World->GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender())
    {
        return;
    }

    FreeSlots.Append(PendingReleaseSlots);
    PendingReleaseSlots.Reset();

    TArray<FTransformFragment> Transforms;
    TArray<FBBBProjectileMotionFragment> Motion;
    TArray<FBBBProjectilePresentationFragment> Presentation;
    TMap<UStaticMesh*, TArray<FTransform>> MeshTransforms;

    EntityQuery.ForEachEntityChunk(Context, [this, World, &Transforms, &Motion, &Presentation, &MeshTransforms](FMassExecutionContext& Chunk)
    {
        const auto ChunkTransforms = Chunk.GetFragmentView<FTransformFragment>();
        const auto ChunkMotion = Chunk.GetFragmentView<FBBBProjectileMotionFragment>();
        auto ChunkPresentation = Chunk.GetMutableFragmentView<FBBBProjectilePresentationFragment>();
        const auto ChunkLife = Chunk.GetFragmentView<FBBBProjectileLifetimeFragment>();

        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            auto& Visual = ChunkPresentation[Index];
            const bool bEnding = ChunkLife[Index].bPendingDestroy
                || ChunkLife[Index].RemainingSeconds <= Chunk.GetDeltaTimeSeconds();
            // 池里的空闲实体也能匹配这个查询 不给它们分配显示位置
            if (!ChunkMotion[Index].bInitialized)
            {
                continue;
            }

            if (!bEnding && Visual.Mesh.IsValid())
            {
                MeshTransforms.FindOrAdd(Visual.Mesh.Get()).Add(Visual.MeshRelativeTransform * ChunkTransforms[Index].GetTransform());
            }

            if (!Visual.Channel.IsValid() || !Visual.System.IsValid())
            {
                continue;
            }

            if (ActiveChannel.IsValid() && ActiveChannel != Visual.Channel)
            {
                ensureMsgf(false, TEXT("同一世界的子弹表现必须使用同一个 Niagara 数据通道"));
                continue;
            }

            if (ActiveSystem.IsValid() && ActiveSystem != Visual.System)
            {
                ensureMsgf(false, TEXT("同一世界的子弹表现必须使用同一个 Niagara 系统"));
                continue;
            }

            ActiveChannel = Visual.Channel;
            ActiveSystem = Visual.System;

            if (bEnding && Visual.Slot == INDEX_NONE
                && ChunkTransforms[Index].GetTransform().GetLocation().Equals(ChunkMotion[Index].SpawnLocation, UE_SMALL_NUMBER))
            {
                continue;
            }

            auto *Display = World->GetSubsystem<UBBBProjectilePresentationSubsystem>();
            Display->PrepareTracer(Visual.Channel.Get(), Visual.System.Get());
            if (!Display->IsReady(Visual.Channel.Get(), Visual.System.Get()))
            {
                continue;
            }

            if (Visual.Slot == INDEX_NONE)
            {
                Visual.Slot = FreeSlots.IsEmpty() ? NextSlot++ : FreeSlots.Pop(EAllowShrinking::No);
                Visual.bSpawnPending = true;
            }

            if (Visual.Slot == INDEX_NONE)
            {
                continue;
            }

            // 这帧先送出轨迹结束的信息 下一帧再把显示槽给别的实体
            Visual.bVisualAlive = !bEnding;
            Transforms.Add(ChunkTransforms[Index]);
            Motion.Add(ChunkMotion[Index]);
            Presentation.Add(Visual);
            Visual.bSpawnPending = false;

            if (!Visual.bVisualAlive)
            {
                PendingReleaseSlots.Add(Visual.Slot);
                Visual.Slot = INDEX_NONE;
            }
        }
    });

    World->GetSubsystem<UBBBProjectilePresentationSubsystem>()->UpdateMeshes(MeshTransforms);

    if (!Presentation.IsEmpty())
    {
        FBBBProjectilePresentation::Publish(*World, Transforms, Motion, Presentation);
    }
}
