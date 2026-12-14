#include "BBBMonsterHitReactionProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"

#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/HitReaction/BBBMonsterHitReactionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterPresentationActor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterPresentationComponent.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterBloodPresentationSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Presentation/BBBMonsterPresentationProcessor.h"
#include "MassActorSubsystem.h"
#include "MassExecutionContext.h"
#include "MassLODSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"

UBBBMonsterHitReactionProcessor::UBBBMonsterHitReactionProcessor()
    : EntityQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    bRequiresGameThreadExecution = true;
    QueryBasedPruning = EMassQueryBasedPruning::Never;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::AllNetModes);
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Presentation;
    ExecutionOrder.ExecuteAfter.Add(BBBMassProcessingGroups::Decision);
    ExecutionOrder.ExecuteBefore.Add(UBBBMonsterPresentationProcessor::StaticClass()->GetFName());
}

void UBBBMonsterHitReactionProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>&)
{
    EntityQuery.AddRequirement<FBBBMonsterHitReactionFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
}

void UBBBMonsterHitReactionProcessor::Execute(FMassEntityManager&, FMassExecutionContext& Context)
{
    UWorld* World = Context.GetWorld();
    FBBBMonsterProfileScope ProfileScope(World, EBBBMonsterProfileSlot::HitReact);
    const bool bCanRenderBlood = World && World->GetNetMode() != NM_DedicatedServer && FApp::CanEverRender();
    TArray<FVector, TInlineAllocator<2>> Views;
    if (bCanRenderBlood)
    {
        if (const auto* LOD = World->GetSubsystem<UMassLODSubsystem>())
        {
            for (const auto& Viewer : LOD->GetViewers())
            {
                if (const auto* Controller = Viewer.GetPlayerController();
                    Viewer.Handle.IsValid() && Viewer.bEnabled && Controller && Controller->GetLocalPlayer())
                {
                    Views.Add(Viewer.Location);
                }
            }
        }
    }
    const bool bHasLocalViewers = !Views.IsEmpty();
    const int32 MaxImpactsPerFrame = (World && World->WorldType == EWorldType::EditorPreview) ? 64 : 8;
    constexpr double MaxBloodDistSq = FMath::Square(2500.0);
    int32 QueuedImpacts = 0;

    TMap<const UBBBMonsterBloodPresentationDefinition*, TArray<FBBBMonsterBloodImpact>> Batches;
    EntityQuery.ForEachEntityChunk(Context,
        [bCanRenderBlood, bHasLocalViewers, MaxImpactsPerFrame, &Views, &QueuedImpacts, &Batches](FMassExecutionContext& Chunk)
    {
        auto Hits = Chunk.GetMutableFragmentView<FBBBMonsterHitReactionFragment>();
        const auto Definitions = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        const float Dt = Chunk.GetDeltaTimeSeconds();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            auto& Hit = Hits[Index];
            Hit.Age = FMath::Min(Hit.Age + Dt, 10.0f);
            // 最近一次命中的数据会保留多帧 检查编号避免每帧重复播放
            if (Hit.Serial == Hit.PublishedSerial)
            {
                continue;
            }
            // 太远或超出显示预算时也记为已处理 以后走近不补播旧效果
            Hit.PublishedSerial = Hit.Serial;
            if (!bCanRenderBlood || QueuedImpacts >= MaxImpactsPerFrame || Hit.Age > 0.2f)
            {
                continue;
            }
            if (bHasLocalViewers)
            {
                double MinDistSq = TNumericLimits<double>::Max();
                for (const FVector& View : Views)
                {
                    MinDistSq = FMath::Min(MinDistSq, FVector::DistSquared(Hit.Position, View));
                }
                if (MinDistSq > MaxBloodDistSq)
                {
                    continue;
                }
            }
            const auto* Definition = Definitions[Index].Definition.Get();
            const auto* Settings = Definition && Definition->Presentation ? Definition->Presentation->Blood.Get() : nullptr;
            if (Settings)
            {
                Batches.FindOrAdd(Settings).Add({Hit.Position, Hit.Direction, Hit.Normal, Hit.Region, Hit.Serial});
                ++QueuedImpacts;
            }
        }
    });
    if (!bCanRenderBlood)
    {
        return;
    }
    if (auto* Presentation = World->GetSubsystem<UBBBMonsterBloodPresentationSubsystem>())
    {
        Presentation->AdvancePresentation(Context.GetDeltaTimeSeconds());
        for (const auto& Batch : Batches)
        {
            Presentation->Publish(*Batch.Key, Batch.Value);
        }
    }
}
