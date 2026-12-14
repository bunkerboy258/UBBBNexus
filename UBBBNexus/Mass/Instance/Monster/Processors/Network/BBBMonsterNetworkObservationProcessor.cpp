#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Network/BBBMonsterNetworkObservationProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterTraversalFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterSpecialFragment.h"

#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "MassExecutionContext.h"
#include "MassEntitySubsystem.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Spawn/BBBMonsterVariationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Network/BBBMassNetworkActor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterDamageFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehaviorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterGoreFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMobilityFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"
#include "Engine/NetConnection.h"

UBBBMonsterNetworkObservationProcessor::UBBBMonsterNetworkObservationProcessor()
    : EntityQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    QueryBasedPruning = EMassQueryBasedPruning::Never;
    bRequiresGameThreadExecution = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::AllNetModes);
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Network;
    ExecutionOrder.ExecuteAfter.Add(BBBMassProcessingGroups::Collision);
}

void UBBBMonsterNetworkObservationProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>&)
{
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FBBBMonsterDamageFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FBBBMonsterBehaviorFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FBBBMonsterVariationFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FBBBMonsterGoreFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FBBBMonsterTraversalFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FBBBMonsterMobilityFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FBBBMonsterSpecialFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
}

void UBBBMonsterNetworkObservationProcessor::Execute(FMassEntityManager&, FMassExecutionContext& Context)
{
    UWorld* World = Context.GetWorld();
    FBBBMonsterProfileScope ProfileScope(World, EBBBMonsterProfileSlot::Network);
    if (!World || (World->GetNetMode() == NM_Standalone && !World->IsRecordingReplay()))
    {
        return;
    }
    if (UBBBMonsterFrameSnapshotSubsystem::IsProfilingEnabled() && World->GetNetMode() != NM_Client)
    {
        int32 OpenPeers = 0;
        for (auto It = World->GetPlayerControllerIterator(); It; ++It)
        {
            const auto* Controller = It->Get();
            const auto* Conn = Controller ? Controller->GetNetConnection() : nullptr;
            if (Conn && Conn->GetConnectionState() == USOCK_Open)
            {
                ++OpenPeers;
            }
        }
        if (auto* Prof = World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>())
        {
            Prof->RecordCombatTurnover(-1, 0, 0, OpenPeers);
        }
    }

    const bool bHost = World->GetNetMode() != NM_Client;
    const bool bUpdateAction = World->GetTimeSeconds() >= NextPublishTime;
    if (bUpdateAction)
    {
        NextPublishTime = World->GetTimeSeconds() + 0.1f;
    }
    ABBBMassNetworkActor* Transport = nullptr;
    for (TActorIterator<ABBBMassNetworkActor> It(World); It; ++It)
    {
        Transport = *It;
        break;
    }
    if (bHost)
    {
        if (Transport == nullptr)
        {
            Transport = World->SpawnActor<ABBBMassNetworkActor>();
        }
    }
    if (Transport == nullptr)
    {
        return;
    }

    const APlayerController* LocalController = World->GetFirstPlayerController();
    const APlayerState* LocalPlayer = LocalController != nullptr
        ? LocalController->GetPlayerState<APlayerState>() : nullptr;
    const int32 LocalPlayerId = LocalPlayer != nullptr ? LocalPlayer->GetPlayerId() : INDEX_NONE;
    if (bHost)
    {
        Transport->BeginPublish();
    }

    // 房主把每只小怪当前的状态交给网络载体 没变化的部分可以沿用上次结果
    if (bHost)
    {
        EntityQuery.ForEachEntityChunk(Context, [Transport, bUpdateAction](FMassExecutionContext& Chunk)
        {
            const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
            const auto Velocity = Chunk.GetFragmentView<FMassVelocityFragment>();
            const auto Behavior = Chunk.GetFragmentView<FBBBMonsterBehaviorFragment>();
            auto Network = Chunk.GetMutableFragmentView<FBBBMonsterNetworkFragment>();
            const auto Variation = Chunk.GetFragmentView<FBBBMonsterVariationFragment>();
            const auto Gore = Chunk.GetFragmentView<FBBBMonsterGoreFragment>();
            const auto Mobility = Chunk.GetFragmentView<FBBBMonsterMobilityFragment>();
            const auto Specials = Chunk.GetFragmentView<FBBBMonsterSpecialFragment>();
            const auto Traversals = Chunk.GetFragmentView<FBBBMonsterTraversalFragment>();
            const auto Damage = Chunk.GetFragmentView<FBBBMonsterDamageFragment>();
            for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
            {
                const FGuid Id = Network[Index].InstanceId;
                if (!Id.IsValid())
                {
                    continue;
                }
                const auto Entity = Chunk.GetEntity(Index);
                const auto* Existing = Transport->FindPublishedMonsterBySlot(Id, Network[Index].CachedNetworkSlot);
                const FTransform& Transform = Transforms[Index].GetTransform();
                const FVector Location = Transform.GetLocation();
                const FVector Vel = Velocity[Index].Value;
                bool bDirty = Existing == nullptr
                    || Damage[Index].ContributionsVersion != Network[Index].LastPublishedDamageVersion;
                if (!bDirty)
                {
                    const float CrawlAt = Mobility[Index].bCrawling ? Mobility[Index].CrawlStartedAt : -1.0f;
                    const FBBBMonsterSpecialFact SpecialFact = !Specials.IsEmpty() ? Specials[Index].Fact : FBBBMonsterSpecialFact{};
                    bDirty = Existing->Behavior != Behavior[Index].State
                        || Existing->ActionId != Behavior[Index].ActionId
                        || Existing->StateEnteredTime != Behavior[Index].StateEnteredTime
                        || Existing->CrawlStartedAt != CrawlAt
                        || Existing->Traversal.Serial != Traversals[Index].Fact.Serial
                        || Existing->Traversal.Kind != Traversals[Index].Fact.Kind
                        || Existing->Special.Serial != SpecialFact.Serial
                        || Existing->Special.Phase != SpecialFact.Phase
                        || FMemory::Memcmp(Existing->DismembermentPresets, Gore[Index].DismembermentPresets, sizeof(Existing->DismembermentPresets)) != 0;
                    if (!bDirty && bUpdateAction && Behavior[Index].State != EBBBMonsterBehavior::Dead)
                    {
                        bDirty = !Existing->Location.Equals(Location, 0.5f)
                            || !Existing->Velocity.Equals(Vel, 1.0f)
                            || !Existing->Rotation.Equals(Transform.Rotator(), 0.25f);
                    }
                }
                if (bDirty)
                {
                    FBBBMonsterReplicationItem Item;
                    if (!Specials.IsEmpty())
                    {
                        Item.Special = Specials[Index].Fact;
                    }
                    Item.InstanceId = Id;
                    Item.Definition = Network[Index].Definition.Get();
                    Item.Traversal = Traversals[Index].Fact;
                    Item.BirthSeed = Variation[Index].Seed;
                    FMemory::Memcpy(Item.DismembermentPresets, Gore[Index].DismembermentPresets, sizeof(Item.DismembermentPresets));
                    Item.Location = Location;
                    Item.Rotation = Transform.Rotator();
                    Item.Velocity = Vel;
                    Item.Behavior = Behavior[Index].State;
                    Item.ActionId = Behavior[Index].ActionId;
                    Item.StateEnteredTime = Behavior[Index].StateEnteredTime;
                    Item.CrawlStartedAt = Mobility[Index].bCrawling ? Mobility[Index].CrawlStartedAt : -1.0f;
                    Transport->Publish(MoveTemp(Item), Entity, Damage[Index].Contributions, bUpdateAction, &Network[Index].CachedNetworkSlot);
                    Network[Index].LastPublishedDamageVersion = Damage[Index].ContributionsVersion;
                }
                else
                {
                    Transport->MarkObservedBySlot(Id, Entity, Network[Index].CachedNetworkSlot);
                }
                if (Behavior[Index].State != EBBBMonsterBehavior::Dead)
                {
                    Network[Index].bDamageSubmitted = true;
                }
                else if (!Network[Index].bDamageSubmitted || bDirty)
                {
                    Network[Index].bDamageSubmitted = Transport->CanRetireMonster(Id);
                }
            }
        });
        Transport->EndPublish();
        return;
    }

    // 客机只查自己写入的那份累计值 不替其他玩家上报
    EntityQuery.ForEachEntityChunk(Context, [Transport, LocalPlayerId](FMassExecutionContext& Chunk)
    {
        const auto Damage = Chunk.GetFragmentView<FBBBMonsterDamageFragment>();
        auto Network = Chunk.GetMutableFragmentView<FBBBMonsterNetworkFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            const auto* LocalDamage = Damage[Index].Contributions.Find(LocalPlayerId);
            Network[Index].bDamageSubmitted = Network[Index].InstanceId.IsValid()
                && (LocalDamage == nullptr || Transport->ReportLocalDamage(Network[Index].InstanceId, *LocalDamage));
        }
    });
    // 本轮所有 Chunk 都看完后再一起检查哪些记录需要发出去
    Transport->FlushPendingDamageReports();
}

bool UBBBMonsterNetworkObservationProcessor::QueryIdentity(UWorld& World, FMassEntityHandle Entity, FGuid& Result)
{
    const auto* Entities = World.GetSubsystem<UMassEntitySubsystem>();
    if (!IsInGameThread() || !Entities || !Entities->GetEntityManager().IsEntityValid(Entity))
    {
        return false;
    }
    const auto* State = Entities->GetEntityManager().GetFragmentDataPtr<FBBBMonsterNetworkFragment>(Entity);
    if (!State || !State->InstanceId.IsValid())
    {
        return false;
    }
    Result = State->InstanceId;
    return true;
}
