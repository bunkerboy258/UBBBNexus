#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Spawn/BBBMonsterInitializationProcessor.h"

#include "Engine/World.h"
#include "MassExecutionContext.h"
#include "MassCommandBuffer.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpecialDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterVariationDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Spawn/BBBMonsterVariationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMovementFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterSpawnOwnershipFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehaviorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterInitializationPendingTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"

namespace
{
    uint32 MixBirthBits(uint32 Value)
    {
        Value ^= Value >> 16;
        Value *= 0x7feb352du;
        Value ^= Value >> 15;
        Value *= 0x846ca68bu;
        return Value ^ (Value >> 16);
    }

    float BirthSample(const uint32 Seed, const uint32 Channel)
    {
        return static_cast<float>(MixBirthBits(Seed ^ Channel) >> 8) * (1.0f / 16777216.0f);
    }
}

UBBBMonsterInitializationProcessor::UBBBMonsterInitializationProcessor()
    : PendingQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    bRequiresGameThreadExecution = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::AllNetModes);
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Initialization;
    ExecutionOrder.ExecuteAfter.Add(BBBMassProcessingGroups::Parse);
    ExecutionOrder.ExecuteBefore.Add(BBBMassProcessingGroups::Decision);
}

bool UBBBMonsterInitializationProcessor::InitializeBirth(const FGuid& Identity, const UBBBMonsterDefinition& Definition,
    FBBBMonsterVariationFragment& Variation, FBBBMonsterMovementFragment& Movement, FBBBMonsterBehaviorFragment& Behavior)
{
    const UBBBMonsterVariationDefinition* Settings = Definition.Variation;
    if (!Identity.IsValid() || !Settings || !Settings->IsValid() || !Definition.Presentation)
    {
        return false;
    }

    if (Variation.Seed == 0)
    {
        return false;
    }
    const auto& StyleWeights = Definition.Presentation->Animation.LocomotionWeights;
    if (StyleWeights.ContainsNaN() || StyleWeights.GetMin() < 0
        || StyleWeights.X + StyleWeights.Y + StyleWeights.Z <= 0)
    {
        return false;
    }
    Variation.Infection = static_cast<uint8>(Settings->MinInfection
        + FMath::Min(static_cast<int32>(BirthSample(Variation.Seed, 0x1f83d9abu) * (Settings->MaxInfection - Settings->MinInfection + 1)),
            Settings->MaxInfection - Settings->MinInfection));
    const float Infection = static_cast<float>(Variation.Infection) / 255.0f;
    const float RunnerChance = FMath::Lerp(Settings->LowInfectionRunnerChance, Settings->HighInfectionRunnerChance, Infection);
    const EBBBMonsterSpecialKind SpecialKind = Definition.Special ? Definition.Special->Kind : EBBBMonsterSpecialKind::None;
    const bool bTankWalkOnly = SpecialKind == EBBBMonsterSpecialKind::Tank;
    const bool bCanSprint = !bTankWalkOnly && (SpecialKind == EBBBMonsterSpecialKind::Charger
        || BirthSample(Variation.Seed, 0x5be0cd19u) < RunnerChance);
    Movement.MaxGait = bCanSprint ? EBBBMonsterGait::Sprint : EBBBMonsterGait::Walk;
    const float SpeedNoise = BirthSample(Variation.Seed, 0xa54ff53au) + BirthSample(Variation.Seed, 0x510e527fu) - 1.0f;
    Variation.SpeedScale = 1.0f + SpeedNoise * Settings->SpeedVariation;
    Variation.PhaseOffset = Definition.Presentation->Animation.bRandomPhase ? BirthSample(Variation.Seed, 0x9b05688cu) : 0.0f;
    const auto& Weights = Definition.Presentation->Animation.LocomotionWeights;
    const double Style = BirthSample(Variation.Seed, 0x3c6ef372u) * (Weights.X + Weights.Y + Weights.Z);
    Variation.LocomotionStyle = Style < Weights.X ? 0 : (Style < Weights.X + Weights.Y ? 1 : 2);
    Movement.PatrolSpeed = Definition.PatrolSpeed[Variation.LocomotionStyle] * Variation.SpeedScale;
    Movement.WalkSpeed = Definition.WalkSpeed[Variation.LocomotionStyle] * Variation.SpeedScale;
    Movement.WalkerChaseWalkSpeed = Definition.WalkSpeed[Variation.LocomotionStyle] * FMath::Clamp(
                Definition.WalkerChaseWalkSpeed[Variation.LocomotionStyle] / Definition.WalkSpeed[Variation.LocomotionStyle] * Variation.SpeedScale,
                0.8f, 1.2f);
    Movement.WalkerRunDistance = bTankWalkOnly ? 0.0f : FMath::Lerp(Definition.WalkerRunDistanceMin, Definition.WalkerRunDistanceMax,
        BirthSample(Variation.Seed, 0x428a2f98u));
    Movement.RunSpeed = Definition.RunSpeed[Variation.LocomotionStyle] * Variation.SpeedScale;
    Movement.SprintSpeed = Definition.SprintSpeed[Variation.LocomotionStyle] * Variation.SpeedScale;
    Movement.Acceleration = Definition.Acceleration * (1.0f + (BirthSample(Variation.Seed, 0xbb67ae85u) * 2.0f - 1.0f) * Settings->AccelerationVariation);
    Behavior.AlertDuration = Definition.AlertDuration * (1.0f + (BirthSample(Variation.Seed, 0x6a09e667u) * 2.0f - 1.0f) * Settings->AlertVariation);
    return true;
}

void UBBBMonsterInitializationProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    PendingQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
    // 只有还带着待初始化标记的小怪才会进来 处理过的整类实体可以跳过
    PendingQuery.AddTagRequirement<FBBBMonsterInitializationPendingTag>(EMassFragmentPresence::All);
    PendingQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadWrite);
    PendingQuery.AddRequirement<FBBBMonsterVariationFragment>(EMassFragmentAccess::ReadWrite);
    PendingQuery.AddRequirement<FBBBMonsterMovementFragment>(EMassFragmentAccess::ReadWrite);
    PendingQuery.AddRequirement<FBBBMonsterSpawnOwnershipFragment>(EMassFragmentAccess::ReadOnly);
    PendingQuery.AddRequirement<FBBBMonsterBehaviorFragment>(EMassFragmentAccess::ReadWrite);
}

void UBBBMonsterInitializationProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    const bool bHost = Context.GetWorld()->GetNetMode() != NM_Client;
    PendingQuery.ForEachEntityChunk(Context, [bHost](FMassExecutionContext& Chunk)
    {
        auto Network = Chunk.GetMutableFragmentView<FBBBMonsterNetworkFragment>();
        auto Variation = Chunk.GetMutableFragmentView<FBBBMonsterVariationFragment>();
        auto Movement = Chunk.GetMutableFragmentView<FBBBMonsterMovementFragment>();
        const auto Ownership = Chunk.GetFragmentView<FBBBMonsterSpawnOwnershipFragment>();
        auto Behavior = Chunk.GetMutableFragmentView<FBBBMonsterBehaviorFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            if (!Network[Index].InstanceId.IsValid() && bHost)
            {
                Network[Index].InstanceId = FGuid::NewGuid();
            }
            if (Variation[Index].Seed == 0 && bHost)
            {
                Variation[Index].Seed = static_cast<uint32>(FMath::Rand()) | 1u;
            }
            // 镜像可能还没有收到出生标识和随机种子 先保留标记等下一轮
            if (!Network[Index].InstanceId.IsValid() || Variation[Index].Seed == 0)
            {
                continue;
            }
            const UBBBMonsterDefinition* Definition = Network[Index].Definition.Get();
            if (!ensureMsgf(Definition && InitializeBirth(Network[Index].InstanceId, *Definition, Variation[Index], Movement[Index], Behavior[Index]),
                TEXT("[BBBMonsterVariation]Invalid birth configuration Entity=%d"), Chunk.GetEntity(Index).Index))
            {
                continue;
            }
            if (bHost && Ownership[Index].Source == EBBBMonsterSpawnSource::Population && !Definition->Special)
            {
                Movement[Index].MaxGait = EBBBMonsterGait::Sprint;
                Movement[Index].SprintDistance = 0.0f;
            }
            // 删掉 Tag 后实体可能换到另一种 Archetype 当前块里的排列也会变
            // 先把操作记到命令缓冲区 等 Mass 能安全移动实体时再执行
            Chunk.Defer().RemoveTag<FBBBMonsterInitializationPendingTag>(Chunk.GetEntity(Index));
        }
    });
}
