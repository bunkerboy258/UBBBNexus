#include "BBBMonsterFrameSnapshotProcessor.h"

#include "BBBMonsterFrameSnapshotSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"
#include "Engine/World.h"
#include "MassExecutionContext.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

UBBBMonsterFrameSnapshotProcessor::UBBBMonsterFrameSnapshotProcessor()
    : MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Parse;
    ExecutionOrder.ExecuteBefore.Add(BBBMassProcessingGroups::Decision);
    ExecutionOrder.ExecuteBefore.Add(BBBMassProcessingGroups::Movement);
    ExecutionOrder.ExecuteBefore.Add(BBBMassProcessingGroups::Presentation);
    bRequiresGameThreadExecution = true;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::AllNetModes);
}

void UBBBMonsterFrameSnapshotProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    MonsterQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
    MonsterQuery.AddSubsystemRequirement<UBBBMonsterFrameSnapshotSubsystem>(EMassFragmentAccess::ReadWrite);
}

void UBBBMonsterFrameSnapshotProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(BBBMonsterFrameSnapshot);
    UWorld* World = Context.GetWorld();
    if (!World)
    {
        return;
    }
    auto* SnapshotSubsystem = World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>();
    if (!SnapshotSubsystem)
    {
        return;
    }
    FBBBMonsterProfileScope ProfileScope(World, EBBBMonsterProfileSlot::Snapshot);
    // 在游戏线程读取世界时间和玩家位置 后面的避让可以直接读这一份
    SnapshotSubsystem->BeginFrameCapture(*World, Context.GetDeltaTimeSeconds());
    const auto& ExistingSampling = SnapshotSubsystem->GetSnapshot().AnimationSampling;
    MonsterQuery.ForEachEntityChunk(Context, [SnapshotSubsystem, &ExistingSampling](FMassExecutionContext& Chunk)
    {
        const auto Networks = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        for (int32 Index = 0; Index < Networks.Num(); ++Index)
        {
            const auto& DefKey = Networks[Index].Definition;
            // 同一配置的怪物共用动画采样数据 已经准备过就不必再查资产
            if (!ExistingSampling.Contains(DefKey))
            {
                SnapshotSubsystem->EnsureDefinitionCached(DefKey);
            }
        }
    });
}
