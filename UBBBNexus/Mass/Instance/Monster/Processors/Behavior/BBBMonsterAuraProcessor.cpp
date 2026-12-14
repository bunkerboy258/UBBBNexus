#include "BBBMonsterAuraProcessor.h"

#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpecialDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterAuraFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterSpecialFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Health/BBBMonsterDamageProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"

UBBBMonsterAuraProcessor::UBBBMonsterAuraProcessor() : MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    // 可以由工作线程执行 是否到了刷新时间优先看本帧快照
    bRequiresGameThreadExecution = false;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::AllNetModes);
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Decision;
    ExecutionOrder.ExecuteAfter.Add(BBBMassProcessingGroups::Parse);
    ExecutionOrder.ExecuteBefore.Add(UBBBMonsterDamageProcessor::StaticClass()->GetFName());
    ExecutionOrder.ExecuteBefore.Add(BBBMassProcessingGroups::Movement);
}

void UBBBMonsterAuraProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>&)
{
    MonsterQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
    MonsterQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterAuraFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FBBBMonsterHealthFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterSpecialFragment>(EMassFragmentAccess::ReadWrite, EMassFragmentPresence::Optional);
    MonsterQuery.AddSubsystemRequirement<UBBBMonsterFrameSnapshotSubsystem>(EMassFragmentAccess::ReadOnly);
}

void UBBBMonsterAuraProcessor::Execute(FMassEntityManager&, FMassExecutionContext& Context)
{
    UWorld* World = Context.GetWorld();
    if (!World)
    {
        return;
    }
    const auto* SnapshotSub = World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>();
    const float Now = (SnapshotSub && SnapshotSub->GetSnapshot().bValid)
        ? SnapshotSub->GetSnapshot().WorldTime
        : World->GetTimeSeconds();
    if (Now < NextRefreshTime)
    {
        return;
    }
    const float TickStep = 0.15f;
    NextRefreshTime = Now + TickStep;
    const bool bHost = World->GetNetMode() != NM_Client;
    TArray<FVector, TInlineAllocator<8>> Sources;
    // 先找出本轮正在强化周围同伴的个体 统一记下它们的位置
    MonsterQuery.ForEachEntityChunk(Context, [bHost, Now, TickStep, &Sources](FMassExecutionContext& Chunk)
    {
        auto Specials = Chunk.GetMutableFragmentView<FBBBMonsterSpecialFragment>();
        if (Specials.IsEmpty())
        {
            return;
        }
        const auto Positions = Chunk.GetFragmentView<FTransformFragment>();
        const auto Health = Chunk.GetFragmentView<FBBBMonsterHealthFragment>();
        const auto Network = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        auto Auras = Chunk.GetMutableFragmentView<FBBBMonsterAuraFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            const auto* Definition = Network[Index].Definition.Get();
            const auto* Rule = Definition ? Definition->Special.Get() : nullptr;
            if (!Rule || Rule->Kind != EBBBMonsterSpecialKind::Tank)
            {
                continue;
            }
            auto& Special = Specials[Index];
            auto& Fact = Special.Fact;
            if (Health[Index].CurrentHealth <= 0.0f)
            {
                if (bHost && Fact.Phase != 0)
                {
                    Fact.Phase = 0;
                    ++Fact.Serial;
                }
                continue;
            }
            const FVector Location = Positions[Index].GetTransform().GetLocation();
            if (bHost)
            {
                if (Fact.Phase == 6)
                {
                    if (Now >= Fact.StartedAt + Fact.Duration)
                    {
                        Fact.Phase = 0;
                        ++Fact.Serial;
                        Special.ReadyAt = Now + Rule->Cooldown;
                    }
                }
                else
                {
                    // 第一次激活也要等冷却结束 避免刚出生就触发
                    if (Special.ReadyAt <= 0.0f)
                    {
                        Special.ReadyAt = Now + Rule->Cooldown;
                    }
                    else if (Now >= Special.ReadyAt)
                    {
                        ++Fact.Serial;
                        Fact.Phase = 6;
                        Fact.StartedAt = Now;
                        Fact.Duration = Rule->FrenzyDuration;
                    }
                }
            }
            if (Fact.Phase == 6)
            {
                if (Health[Index].CurrentHealth < Health[Index].MaxHealth)
                {
                    // 强化期间按经过的时间回复自身生命 不超过已损失的部分
                    const float Missing = Health[Index].MaxHealth - Health[Index].CurrentHealth;
                    Auras[Index].HealedHealth += FMath::Min(Missing, Health[Index].MaxHealth * 0.08f * TickStep);
                }
                if (Sources.Num() < 8)
                {
                    Sources.Add(Location);
                }
            }
        }
    });
    constexpr float RadiusSq = 1800.0f * 1800.0f;
    const float Until = Now + 0.45f;
    // 所有来源都收集完了 再逐只检查附近有没有正在生效的强化
    MonsterQuery.ForEachEntityChunk(Context, [&Sources, RadiusSq, Until, TickStep](FMassExecutionContext& Chunk)
    {
        const auto Positions = Chunk.GetFragmentView<FTransformFragment>();
        const auto Health = Chunk.GetFragmentView<FBBBMonsterHealthFragment>();
        const auto Network = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        auto Auras = Chunk.GetMutableFragmentView<FBBBMonsterAuraFragment>();
        for (int32 Index = 0; Index < Auras.Num(); ++Index)
        {
            if (Sources.IsEmpty() || Health[Index].CurrentHealth <= 0.0f)
            {
                Auras[Index].FrenzyEndsAt = 0.0f;
                continue;
            }
            const auto* Definition = Network[Index].Definition.Get();
            const auto* Rule = Definition ? Definition->Special.Get() : nullptr;
            if (Rule && Rule->Kind != EBBBMonsterSpecialKind::None)
            {
                Auras[Index].FrenzyEndsAt = 0.0f;
                continue;
            }
            const FVector Location = Positions[Index].GetTransform().GetLocation();
            bool bInside = false;
            for (const FVector& Source : Sources)
            {
                if (FVector::DistSquared2D(Location, Source) <= RadiusSq)
                {
                    bInside = true;
                    break;
                }
            }
            Auras[Index].FrenzyEndsAt = bInside ? Until : 0.0f;
            if (bInside && Health[Index].CurrentHealth < Health[Index].MaxHealth)
            {
                // 累计这一轮应当回复的量 最终生命值交给生命处理器更新
                const float Missing = Health[Index].MaxHealth - Health[Index].CurrentHealth;
                Auras[Index].HealedHealth += FMath::Min(Missing, Health[Index].MaxHealth * 0.15f * TickStep);
            }
        }
    });
}
