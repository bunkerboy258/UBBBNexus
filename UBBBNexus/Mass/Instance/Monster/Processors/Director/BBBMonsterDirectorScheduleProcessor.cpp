#include "BBBMonsterDirectorScheduleProcessor.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "MassCommandBuffer.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDirectorDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpawnDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterDirectorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterDirectorSpawnFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterSpawnOwnershipFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Spawn/BBBMonsterSpawnInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Combat/BBBMonsterTruckCombatSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Spawn/BBBMonsterSpawnProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterDirectorModulePresentationActor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterDirectorTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"

namespace
{
    bool IsRegionActive(const FBBBMonsterSpawnRegionDefinition& Region)
    {
        const auto* Module = Region.Module.Get();
        return !Module || (Module->HasActorBegunPlay() && Module->GetLevel() && Module->GetLevel()->bIsVisible);
    }

    bool ScheduleModuleRound(FBBBMonsterDirectorFragment& State, FBBBMonsterDirectorActiveEvent& Event,
        const FBBBMonsterDirectorEventWaveDefinition& Wave, const int32 Slots, const double Now, const double Scale, const double SoloScale)
    {
        if (Event.RoundTarget == 0)
        {
            const double RoundCount = Scale * Wave.BatchCount;
            Event.RoundTarget = FMath::RoundToInt(RoundCount);
            if (SoloScale < 1.0)
            {
                // 按累计轮次取整 避免小批量逐轮取整吃掉比例
                const double SoloRoundCount = RoundCount * SoloScale;
                Event.RoundTarget = FMath::RoundToInt((Event.RoundIndex + 1) * SoloRoundCount)
                    - FMath::RoundToInt(Event.RoundIndex * SoloRoundCount);
            }
            Event.RegionProgress.SetNum(Wave.RegionIds.Num());
        }
        constexpr int32 MaxEmptyAttempts = 3;
        constexpr int32 MultiRegionBatch = 8;
        const int32 First = Event.RegionIndex + 1;
        bool bUnfinished = false;
        for (int32 Offset = 0; Offset < Wave.RegionIds.Num(); ++Offset)
        {
            const int32 Candidate = (First + Offset) % Wave.RegionIds.Num();
            auto& Progress = Event.RegionProgress[Candidate];
            if (Progress.Spawned >= Event.RoundTarget || Progress.EmptyAttempts >= MaxEmptyAttempts)
            {
                continue;
            }
            bUnfinished = true;
            if (Slots <= 0)
            {
                return true;
            }
            const FName RegionId = Wave.RegionIds[Candidate];
            const auto* Region = State.Regions.FindByPredicate([RegionId](const FBBBMonsterSpawnRegionDefinition& Item)
            {
                return Item.Id == RegionId;
            });
            if (!Region || !IsRegionActive(*Region) || !Region->SpawnDefinitionOverride.IsValid())
            {
                ++Progress.EmptyAttempts;
                continue;
            }
            Event.RegionIndex = Candidate;
            auto& Request = State.Queue.AddDefaulted_GetRef();
            Request.Source = EBBBMonsterSpawnSource::EventWave;
            Request.EventId = Event.EventId;
            Request.Definition = Region->SpawnDefinitionOverride;
            Request.Regions.Add(*Region);
            const int32 BatchLimit = Wave.RegionIds.Num() > 1 ? MultiRegionBatch : 512;
            Request.Count = FMath::Min3(Event.RoundTarget - Progress.Spawned, Slots, BatchLimit);
            Request.InitialTargetPlayerId = Event.InitialTargetPlayerId;
            Request.bAlertOnSpawn = Wave.bAlertOnSpawn;
            Event.NextSpawnTime = Now + State.Definition->RetryInterval;
            return true;
        }
        if (bUnfinished)
        {
            Event.NextSpawnTime = Now + State.Definition->RetryInterval;
            return true;
        }
        for (int32 Index = 0; Index < Event.RegionProgress.Num(); ++Index)
        {
            if (Event.RegionProgress[Index].Spawned < Event.RoundTarget)
            {
                UE_LOG(LogTemp, Warning, TEXT("[BBBMonsterDirector] 事件 %s 第 %d 轮 区域 %s 只生成 %d/%d"),
                    *Event.EventId.ToString(), Event.RoundIndex + 1, *Wave.RegionIds[Index].ToString(),
                    Event.RegionProgress[Index].Spawned, Event.RoundTarget);
            }
        }
        ++Event.RoundIndex;
        Event.RoundTarget = 0;
        Event.RegionProgress.Reset();
        Event.NextSpawnTime = Now + Wave.Interval;
        return Wave.Rounds == 0 || Event.RoundIndex < Wave.Rounds;
    }

    struct FPlayerObserver
    {
        FVector Location = FVector::ZeroVector;
        bool bNearTruck = false;
    };

    struct FObserverView
    {
        FVector ViewLocation = FVector::ZeroVector;
        FVector ViewDirection = FVector::ForwardVector;
    };

    struct FReclaimDistances
    {
        double GlobalSquared = 0.0;
        double ConvoySquared = 0.0;
        double RoadStockSquared = 0.0;
        FBox CoveredRoadBounds = FBox(ForceInit);
    };

    void CollectPlayers(UWorld& World, const AActor* Truck, TArray<FPlayerObserver>& Players,
        TArray<FObserverView, TInlineAllocator<8>>& Views)
    {
        constexpr double ConvoyPlayerRadius = 2600.0;
        for (FConstPlayerControllerIterator It = World.GetPlayerControllerIterator(); It; ++It)
        {
            const APlayerController* Controller = It->Get();
            if (Controller && Controller->GetViewTarget())
            {
                auto& View = Views.AddDefaulted_GetRef();
                FRotator ViewRotation;
                Controller->GetPlayerViewPoint(View.ViewLocation, ViewRotation);
                View.ViewDirection = ViewRotation.Vector();
            }
            const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
            if (!Pawn || Controller->IsInState(NAME_Spectating))
            {
                continue;
            }
            if (const auto* Character = Cast<ABBBCharacter>(Pawn); Character && Character->GetLifePhase() == EBBBCharacterLifePhase::Dead)
            {
                continue;
            }
            const FVector Location = Pawn->GetActorLocation();
            const bool bNearTruck = Truck && FVector::DistSquared(Location, Truck->GetActorLocation()) <= FMath::Square(ConvoyPlayerRadius);
            Players.Add({Location, bNearTruck});
        }
    }

    bool IsHiddenFromAll(const UWorld& World, const FVector& Location, const TArray<FObserverView, TInlineAllocator<8>>& Views,
        const FCollisionQueryParams& Params, int32& RemainingTraces)
    {
        for (const FObserverView& View : Views)
        {
            const FVector ToMonster = Location - View.ViewLocation;
            if (ToMonster.SizeSquared() < FMath::Square(2000.0))
            {
                return false;
            }
            if (FVector::DotProduct(ToMonster.GetSafeNormal(), View.ViewDirection) < 0.35)
            {
                continue;
            }
            const FVector VerticalSample = FVector::UpVector * 85.0;
            for (const FVector& Point : {Location, Location + VerticalSample, Location - VerticalSample})
            {
                if (RemainingTraces == 0)
                {
                    return false;
                }
                --RemainingTraces;
                if (!World.LineTraceTestByChannel(View.ViewLocation, Point, ECC_Visibility, Params))
                {
                    return false;
                }
            }
        }
        return !Views.IsEmpty();
    }

    int32 RequestPriority(const EBBBMonsterSpawnSource Source)
    {
        switch (Source)
        {
        case EBBBMonsterSpawnSource::EventWave:
            return 3;
        case EBBBMonsterSpawnSource::DynamicHorde:
            return 2;
        case EBBBMonsterSpawnSource::Population:
            return 1;
        default:
            return 0;
        }
    }

    double ClosestObserverDistance(const FBBBMonsterSpawnRegionDefinition& Region, const TArray<FPlayerObserver>& Players)
    {
        double Distance = TNumericLimits<double>::Max();
        for (const FPlayerObserver& Player : Players)
        {
            Distance = FMath::Min(Distance, static_cast<double>(Region.DistanceToPoint(Player.Location)));
        }
        return Distance;
    }

    void BuildPlayerRingRegions(const TArray<FPlayerObserver>& Players, const float Radius, const float HalfHeight,
        TArray<FBBBMonsterSpawnRegionDefinition>& OutRegions)
    {
        OutRegions.Reset();
        for (int32 Index = 0; Index < Players.Num(); ++Index)
        {
            FBBBMonsterSpawnRegionDefinition Region;
            Region.Id = FName(*FString::Printf(TEXT("DynamicPlayer_%d"), Index));
            Region.Role = EBBBMonsterSpawnRegionRole::Event;
            Region.Shape = EBBBMonsterSpawnRegionShape::Cylinder;
            Region.Transform = FTransform(Players[Index].Location);
            Region.Extent = FVector(Radius, Radius, HalfHeight);
            OutRegions.Add(Region);
        }
    }
}

UBBBMonsterDirectorScheduleProcessor::UBBBMonsterDirectorScheduleProcessor()
    : DirectorQuery(*this), MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    bRequiresGameThreadExecution = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Server | EProcessorExecutionFlags::Standalone);
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Decision;
    ExecutionOrder.ExecuteAfter.Add(BBBMassProcessingGroups::Parse);
    ExecutionOrder.ExecuteAfter.Add(TEXT("BBBMonsterDamageProcessor"));
}

void UBBBMonsterDirectorScheduleProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>&)
{
    DirectorQuery.AddTagRequirement<FBBBMonsterDirectorTag>(EMassFragmentPresence::All);
    DirectorQuery.AddRequirement<FBBBMonsterDirectorFragment>(EMassFragmentAccess::ReadWrite);
    DirectorQuery.AddRequirement<FBBBMonsterDirectorSpawnFragment>(EMassFragmentAccess::ReadWrite);
    DirectorQuery.AddRequirement<FBBBMonsterSpawnFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
    MonsterQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterHealthFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterSpawnOwnershipFragment>(EMassFragmentAccess::ReadOnly);
}

int32 UBBBMonsterDirectorScheduleProcessor::CalculateEventRequest(const FBBBMonsterDirectorEventWaveDefinition& Wave,
    const int32 Spawned, const int32 EventAlive, const int32 WorldSlots)
{
    const int32 EventSlots = FMath::Max(0, Wave.MaxAlive - EventAlive);
    const int32 Remaining = Wave.TotalCount > 0 ? FMath::Max(0, Wave.TotalCount - Spawned) : Wave.BatchCount;
    const int32 Desired = FMath::Min(Wave.BatchCount, Remaining);
    return FMath::Min(512, FMath::Max(0, FMath::Min3(Desired, EventSlots, WorldSlots)));
}

void UBBBMonsterDirectorScheduleProcessor::Execute(FMassEntityManager&, FMassExecutionContext& Context)
{
    UWorld* World = Context.GetWorld();
    const double Now = World->GetTimeSeconds();
    const auto* TruckCombat = World->GetSubsystem<UBBBMonsterTruckCombatSubsystem>();
    const auto* AdvancingTruck = TruckCombat ? TruckCombat->GetAdvancingTruck(Now) : nullptr;
    const FVector TruckLocation = AdvancingTruck ? AdvancingTruck->GetActorLocation() : FVector::ZeroVector;
    const FVector TruckForward = AdvancingTruck ? AdvancingTruck->GetActorForwardVector().GetSafeNormal2D() : FVector::ZeroVector;
    TArray<FPlayerObserver> Players;
    TArray<FObserverView, TInlineAllocator<8>> Views;
    CollectPlayers(*World, AdvancingTruck, Players, Views);
    const int32 PlayerCount = Players.Num();
    const AGameStateBase* GameState = World->GetGameState();
    const bool bSolo = World->GetNetMode() == NM_Standalone || (GameState && GameState->PlayerArray.Num() == 1);

    int32 Reserved = 0;
    int32 WorldLimit = MAX_int32;
    TMap<FGuid, FReclaimDistances> DespawnDistances;
    DirectorQuery.ForEachEntityChunk(Context, [&Reserved, &WorldLimit, &DespawnDistances](FMassExecutionContext& Chunk)
    {
        const auto States = Chunk.GetFragmentView<FBBBMonsterDirectorFragment>();
        const auto Spawns = Chunk.GetFragmentView<FBBBMonsterDirectorSpawnFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            Reserved += FMath::Max(0, Spawns[Index].Reserved - Spawns[Index].Accounted);
            if (const auto* Definition = States[Index].Definition.Get(); Definition && States[Index].bRunning)
            {
                WorldLimit = FMath::Min(WorldLimit, Definition->WorldMaxAlive);
                if (Definition->DespawnDistance > 0.0f && States[Index].InstanceId.IsValid())
                {
                    const double Radius = Definition->DespawnDistance;
                    const double ConvoyRadius = Definition->ConvoyDespawnDistance;
                    const double RoadStockRadius = Definition->CoveredRoadActivationDistance;
                    DespawnDistances.Add(States[Index].InstanceId,
                        {FMath::Square(Radius), FMath::Square(ConvoyRadius > 0.0 ? FMath::Min(Radius, ConvoyRadius) : Radius),
                            FMath::Square(RoadStockRadius + 4500.0), Definition->CoveredRoadPopulationBounds});
                }
            }
        }
    });

    TMap<FGuid, int32> DirectorAlive;
    TMap<TPair<FGuid, FName>, int32> EventAlive;
    TMap<TPair<FGuid, uint32>, TArray<FName>> UnloadedPlacements;
    int32 WorldAlive = 0;
    constexpr uint8 ReclaimSliceCount = 8;
    const uint8 CurrentReclaimSlice = ReclaimSlice;
    ReclaimSlice = (ReclaimSlice + 1) % ReclaimSliceCount;
    FCollisionQueryParams VisibilityParams(SCENE_QUERY_STAT(BBBMonsterDirectorDespawn), false);
    VisibilityParams.MobilityType = EQueryMobilityType::Static;
    int32 RemainingVisibilityTraces = 24;
    int32 RemainingReclaims = 12;
    MonsterQuery.ForEachEntityChunk(Context, [World, &Players, &Views, &DespawnDistances, &DirectorAlive, &EventAlive, &WorldAlive,
        &VisibilityParams, &UnloadedPlacements, &RemainingVisibilityTraces, &RemainingReclaims, CurrentReclaimSlice,
        TruckLocation, TruckForward](FMassExecutionContext& Chunk)
    {
        const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
        const auto Health = Chunk.GetFragmentView<FBBBMonsterHealthFragment>();
        const auto Ownership = Chunk.GetFragmentView<FBBBMonsterSpawnOwnershipFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            if (Health[Index].CurrentHealth <= 0.0f)
            {
                continue;
            }
            const FGuid OwnerId = Ownership[Index].DirectorId;
            if (RemainingReclaims > 0 && !Players.IsEmpty() && OwnerId.IsValid()
                && Chunk.GetEntity(Index).Index % ReclaimSliceCount == CurrentReclaimSlice)
            {
                if (const FReclaimDistances* Distances = DespawnDistances.Find(OwnerId))
                {
                    const FVector Location = Transforms[Index].GetTransform().GetLocation();
                    const bool bBehindTruck = Distances->ConvoySquared < Distances->GlobalSquared
                        && FVector::DotProduct((Location - TruckLocation).GetSafeNormal2D(), TruckForward) < -0.15;
                    const bool bCoveredRoadPopulation = Ownership[Index].Source == EBBBMonsterSpawnSource::Population
                        && Distances->CoveredRoadBounds.IsValid && Distances->CoveredRoadBounds.IsInsideOrOn(Location);
                    const bool bTooFarFromAll = !Players.ContainsByPredicate([&](const FPlayerObserver& Player)
                    {
                        const double RadiusSquared = bBehindTruck && Player.bNearTruck ? Distances->ConvoySquared : Distances->GlobalSquared;
                        const double DistanceSquared = FVector::DistSquared(Location, Player.Location);
                        // 覆盖路段持续上坡 仍在下方的玩家需要保留前方预铺怪
                        return DistanceSquared <= RadiusSquared || (bCoveredRoadPopulation
                            && Location.Z > Player.Location.Z + 250.0 && DistanceSquared <= Distances->RoadStockSquared);
                    });
                    if (bTooFarFromAll && IsHiddenFromAll(*World, Location, Views, VisibilityParams, RemainingVisibilityTraces))
                    {
                        if (!Ownership[Index].StreamedPlacementId.IsNone())
                        {
                            UnloadedPlacements.FindOrAdd({OwnerId, Ownership[Index].Generation}).Add(Ownership[Index].StreamedPlacementId);
                        }
                        --RemainingReclaims;
                        Chunk.Defer().DestroyEntity(Chunk.GetEntity(Index));
                        continue;
                    }
                }
            }
            ++WorldAlive;
            if (OwnerId.IsValid())
            {
                ++DirectorAlive.FindOrAdd(OwnerId);
                if (Ownership[Index].Source == EBBBMonsterSpawnSource::EventWave && !Ownership[Index].EventId.IsNone())
                {
                    ++EventAlive.FindOrAdd(TPair<FGuid, FName>(OwnerId, Ownership[Index].EventId));
                }
            }
        }
    });

    DirectorQuery.ForEachEntityChunk(Context, [World, Now, PlayerCount, bSolo, &Players, &DirectorAlive, &EventAlive, &Reserved, WorldAlive, WorldLimit, &UnloadedPlacements](FMassExecutionContext& Chunk)
    {
        auto States = Chunk.GetMutableFragmentView<FBBBMonsterDirectorFragment>();
        auto Spawns = Chunk.GetMutableFragmentView<FBBBMonsterDirectorSpawnFragment>();
        auto Jobs = Chunk.GetMutableFragmentView<FBBBMonsterSpawnFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            auto& State = States[Index];
            auto& Spawn = Spawns[Index];
            auto& Job = Jobs[Index];
            State.Alive = DirectorAlive.FindRef(State.InstanceId);
            if (const auto* Unloaded = UnloadedPlacements.Find({State.InstanceId, State.Generation}))
            {
                for (const FName Id : *Unloaded)
                {
                    State.ActivatedPopulationRegionIds.Remove(Id);
                }
            }

            const auto* Definition = State.Definition.Get();
            if (!Definition || !State.bRunning)
            {
                continue;
            }
            if (Spawn.Reserved > 0 && !Job.bCreating && Now - Spawn.StartedAt >= Definition->QueryTimeout)
            {
                Reserved -= FMath::Max(0, Spawn.Reserved - Spawn.Accounted);
                State.FinishModuleRequest(Spawn.EventId, Spawn.Accounted);
                State.FinishPopulationRequest(Spawn.PendingPopulationId, Spawn.Accounted, Now);
                Spawn.PendingPopulationId = NAME_None;
                Spawn.Reserved = 0;
                ++Spawn.RequestId;
                Job.bActive = false;
                State.Reason = TEXT("出生查询超时 已释放预留");
            }
            if (Now < State.NextUpdateTime)
            {
                continue;
            }
            State.NextUpdateTime = Now + Definition->UpdateInterval;

            const double Scale = (Definition->AdditionalPlayerScale > 0.0f && PlayerCount > 1)
                ? (1.0 + static_cast<double>(Definition->AdditionalPlayerScale) * (PlayerCount - 1)) : 1.0;

            // 玩家第一次靠近固定区域时 把这一区的生成请求放进队列
            for (const auto& Region : State.Regions)
            {
                const bool bPlaced = Region.Role == EBBBMonsterSpawnRegionRole::Placed;
                if ((!bPlaced && Region.Role != EBBBMonsterSpawnRegionRole::Population)
                    || !IsRegionActive(Region) || State.ActivatedPopulationRegionIds.Contains(Region.Id)
                    || Now < State.PopulationRetryAt.FindRef(Region.Id))
                {
                    continue;
                }
                UBBBMonsterSpawnDefinition* PopDef = Region.SpawnDefinitionOverride.IsValid()
                    ? Region.SpawnDefinitionOverride.Get() : Definition->PopulationSpawnDefinition.Get();
                if (!PopDef)
                {
                    continue;
                }
                const double Radius = Region.ActivationRadius > 0.0f ? Region.ActivationRadius : Definition->PopulationActivationRadius;
                bool bTrigger = (bPlaced && !PopDef->bAvoidVisible) || (Players.IsEmpty() && PopDef->bAllowWithoutObservers);
                bTrigger |= ClosestObserverDistance(Region, Players) <= Radius;
                if (!bTrigger)
                {
                    continue;
                }
                State.ActivatedPopulationRegionIds.Add(Region.Id);
                State.PopulationRetryAt.Remove(Region.Id);
                FBBBMonsterDirectorQueuedRequest Req;
                Req.Source = EBBBMonsterSpawnSource::Population;
                Req.Definition = PopDef;
                Req.Regions.Add(Region);
                Req.Count = FMath::Clamp(bPlaced ? Region.PopulationCount : FMath::RoundToInt(Region.PopulationCount * Scale), 1, 512);
                if (PopDef->bAvoidVisible)
                {
                    Req.Count = State.PopulationRemaining.FindOrAdd(Region.Id, Req.Count);
                }
                Req.bAlertOnSpawn = Region.bAlertOnSpawn;
                State.Queue.Add(MoveTemp(Req));
            }

            // 按预设事件各自的进度检查是否该开始下一轮
            for (int32 EventIdx = State.ActiveEvents.Num() - 1; EventIdx >= 0; --EventIdx)
            {
                auto& Event = State.ActiveEvents[EventIdx];
                const auto* WaveDef = Definition->FindEventWave(Event.EventId);
                if (!WaveDef || (WaveDef->Rounds == INDEX_NONE && !WaveDef->SpawnDefinition))
                {
                    State.ActiveEvents.RemoveAt(EventIdx);
                    continue;
                }
                const bool bInFlight = (Spawn.Reserved > 0 && Spawn.Source == EBBBMonsterSpawnSource::EventWave && Spawn.EventId == Event.EventId)
                    || State.Queue.ContainsByPredicate([Id = Event.EventId](const FBBBMonsterDirectorQueuedRequest& Item)
                    {
                        return Item.Source == EBBBMonsterSpawnSource::EventWave && Item.EventId == Id;
                    });
                if (bInFlight || Now < Event.NextSpawnTime)
                {
                    continue;
                }
                const int32 CurrentEventAlive = EventAlive.FindRef(TPair<FGuid, FName>(State.InstanceId, Event.EventId));
                const int32 WorldSlots = FMath::Max(0, WorldLimit - WorldAlive - Reserved);
                const float* SoloMultiplier = bSolo ? Definition->SoloEventCountScales.Find(Event.EventId) : nullptr;
                const double SoloScale = SoloMultiplier ? FMath::Clamp(static_cast<double>(*SoloMultiplier), 0.01, 1.0) : 1.0;
                if (WaveDef->Rounds != INDEX_NONE)
                {
                    const int32 EventLimit = FMath::RoundToInt32(FMath::Min(Scale * WaveDef->MaxAlive, static_cast<double>(WorldLimit)));
                    const int32 Slots = FMath::Min(WorldSlots, EventLimit - CurrentEventAlive);
                    if (!ScheduleModuleRound(State, Event, *WaveDef, Slots, Now, Scale, SoloScale))
                    {
                        State.ActiveEvents.RemoveAt(EventIdx);
                    }
                    continue;
                }
                auto ScaledWave = *WaveDef;
                if (Scale > 1.0)
                {
                    ScaledWave.MaxAlive = FMath::RoundToInt32(FMath::Min(Scale * ScaledWave.MaxAlive, static_cast<double>(WorldLimit)));
                    ScaledWave.BatchCount = FMath::RoundToInt32(FMath::Min(Scale * ScaledWave.BatchCount, static_cast<double>(ScaledWave.MaxAlive)));
                    if (ScaledWave.TotalCount > 0)
                    {
                        ScaledWave.TotalCount = FMath::RoundToInt32(Scale * ScaledWave.TotalCount);
                    }
                }
                if (SoloScale < 1.0)
                {
                    if (ScaledWave.TotalCount > 0)
                    {
                        ScaledWave.TotalCount = FMath::Max(1, FMath::RoundToInt32(SoloScale * ScaledWave.TotalCount));
                    }
                    if (ScaledWave.TotalCount == 0 && ScaledWave.Mode == EBBBMonsterDirectorEventWaveMode::Sustained)
                    {
                        ScaledWave.BatchCount = FMath::Max(1, FMath::RoundToInt32(SoloScale * ScaledWave.BatchCount));
                    }
                }
                if (ScaledWave.TotalCount > 0 && Event.Spawned >= ScaledWave.TotalCount)
                {
                    State.ActiveEvents.RemoveAt(EventIdx);
                    continue;
                }
                const int32 RequestCount = CalculateEventRequest(ScaledWave, Event.Spawned, CurrentEventAlive, WorldSlots);
                if (RequestCount <= 0)
                {
                    Event.NextSpawnTime = Now + Definition->RetryInterval;
                    continue;
                }
                TArray<FBBBMonsterSpawnRegionDefinition> TargetRegions;
                if (!WaveDef->RegionIds.IsEmpty())
                {
                    for (const auto& Region : State.Regions)
                    {
                        if (WaveDef->RegionIds.Contains(Region.Id))
                        {
                            TargetRegions.Add(Region);
                        }
                    }
                }
                else if (!Players.IsEmpty())
                {
                    const float Radius = WaveDef->SpawnDefinition->MaxPlayerDistance > 0.0f
                        ? WaveDef->SpawnDefinition->MaxPlayerDistance : Definition->DynamicHordeSampleRadius;
                    BuildPlayerRingRegions(Players, Radius, Definition->DynamicHordeSampleHalfHeight, TargetRegions);
                }
                if (TargetRegions.IsEmpty())
                {
                    Event.NextSpawnTime = Now + Definition->RetryInterval;
                    continue;
                }
                FBBBMonsterDirectorQueuedRequest Req;
                Req.Source = EBBBMonsterSpawnSource::EventWave;
                Req.EventId = Event.EventId;
                Req.Definition = WaveDef->SpawnDefinition;
                Req.Regions = MoveTemp(TargetRegions);
                Req.Count = RequestCount;
                Req.InitialTargetPlayerId = Event.InitialTargetPlayerId;
                Req.bAlertOnSpawn = WaveDef->bAlertOnSpawn;
                State.Queue.Add(MoveTemp(Req));
                Event.NextSpawnTime = Now + WaveDef->Interval;
            }

            // 动态波次从已登记的环境区域里选位置
            if (Definition->bEnableDynamicHorde && !State.bDynamicHordePaused)
            {
                const bool bPausedByEvent = Definition->bPauseDynamicHordeDuringEvent && !State.ActiveEvents.IsEmpty();
                if (bPausedByEvent)
                {
                    if (State.NextDynamicHordeTime > 0.0)
                    {
                        State.NextDynamicHordeTime += Definition->UpdateInterval;
                    }
                }
                else if (State.NextDynamicHordeTime <= 0.0)
                {
                    FRandomStream Random(UBBBMonsterSpawnProcessor::RandomBits(State.Seed, ++State.DynamicHordeCounter, 0x511u));
                    State.NextDynamicHordeTime = Now + Random.FRandRange(Definition->DynamicHordeMinInterval, Definition->DynamicHordeMaxInterval);
                }
                else if (Now >= State.NextDynamicHordeTime && !Players.IsEmpty())
                {
                    const bool bAlreadyQueued = State.Queue.ContainsByPredicate([](const FBBBMonsterDirectorQueuedRequest& Item)
                    {
                        return Item.Source == EBBBMonsterSpawnSource::DynamicHorde;
                    });
                    if (!bAlreadyQueued)
                    {
                        FBBBMonsterDirectorQueuedRequest Req;
                        Req.Source = EBBBMonsterSpawnSource::DynamicHorde;
                        TArray<const FBBBMonsterSpawnRegionDefinition*> Eligible;
                        for (const auto& Region : State.Regions)
                        {
                            if (Region.Role == EBBBMonsterSpawnRegionRole::Ambient && IsRegionActive(Region)
                                && Players.ContainsByPredicate([&](const FPlayerObserver& Player)
                                {
                                    return Region.DistanceToPoint(Player.Location) <= Definition->DynamicHordeSampleRadius;
                                }))
                            {
                                Eligible.Add(&Region);
                            }
                        }
                        if (!Eligible.IsEmpty())
                        {
                            const auto& Region = *Eligible[State.DynamicHordeCounter % Eligible.Num()];
                            Req.Definition = Region.SpawnDefinitionOverride;
                            Req.Regions.Add(Region);
                        }
                        Req.Count = FMath::Clamp(FMath::RoundToInt32(Scale * Definition->DynamicHordeBatchCount), 1, 512);
                        Req.bAlertOnSpawn = Definition->bDynamicHordeAlertOnSpawn;
                        if (!Req.Regions.IsEmpty())
                        {
                            State.Queue.Add(MoveTemp(Req));
                        }
                    }
                    FRandomStream Random(UBBBMonsterSpawnProcessor::RandomBits(State.Seed, ++State.DynamicHordeCounter, 0x511u));
                    State.NextDynamicHordeTime = Now + Random.FRandRange(Definition->DynamicHordeMinInterval, Definition->DynamicHordeMaxInterval);
                }
            }

            // 上面几种来源共用一条队列 这里按优先级取下一次申请
            if (Spawn.Reserved > 0 || Job.bCreating || State.Queue.IsEmpty())
            {
                continue;
            }
            State.Queue.RemoveAll([&](const FBBBMonsterDirectorQueuedRequest& Request)
            {
                if (Players.IsEmpty() || Request.Source != EBBBMonsterSpawnSource::Population || Request.Regions.IsEmpty()
                    || !Request.Definition.IsValid() || !Request.Definition->bAvoidVisible)
                {
                    return false;
                }
                const auto& Region = Request.Regions[0];
                const float Radius = Region.ActivationRadius > 0.0f ? Region.ActivationRadius : Definition->PopulationActivationRadius;
                if (ClosestObserverDistance(Region, Players) <= Radius + 1500.0f)
                {
                    return false;
                }
                State.ActivatedPopulationRegionIds.Remove(Region.Id);
                return true;
            });
            if (State.Queue.IsEmpty())
            {
                continue;
            }
            int32 BestQueueIndex = 0;
            for (int32 QueueIndex = 1; QueueIndex < State.Queue.Num(); ++QueueIndex)
            {
                const auto& Candidate = State.Queue[QueueIndex];
                const auto& Best = State.Queue[BestQueueIndex];
                if (RequestPriority(Candidate.Source) > RequestPriority(Best.Source)
                    || (Candidate.Source == EBBBMonsterSpawnSource::Population && Best.Source == Candidate.Source
                        && !Candidate.Regions.IsEmpty() && !Best.Regions.IsEmpty()
                        && ClosestObserverDistance(Candidate.Regions[0], Players) < ClosestObserverDistance(Best.Regions[0], Players)))
                {
                    BestQueueIndex = QueueIndex;
                }
            }
            const int32 WorldSlots = FMath::Max(0, WorldLimit - WorldAlive - Reserved);
            if (WorldSlots <= 0)
            {
                State.Reason = TEXT("等待世界存活额度");
                continue;
            }
            const auto& Next = State.Queue[BestQueueIndex];
            constexpr int32 RoadStockWaveReserve = 80;
            const bool bRemoteRoadStock = Next.Source == EBBBMonsterSpawnSource::Population && !Next.Regions.IsEmpty()
                && Next.Regions[0].bUseLocalNavigationAnchor
                && ClosestObserverDistance(Next.Regions[0], Players) > Definition->DespawnDistance;
            const int32 AvailableSlots = bRemoteRoadStock ? WorldSlots - RoadStockWaveReserve : WorldSlots;
            if (AvailableSlots <= 0)
            {
                continue;
            }
            FBBBMonsterDirectorQueuedRequest NextReq = MoveTemp(State.Queue[BestQueueIndex]);
            State.Queue.RemoveAt(BestQueueIndex);
            const auto* SpawnDef = NextReq.Definition.Get();
            const int32 FinalCount = FMath::Min(NextReq.Count, AvailableSlots);
            if (!SpawnDef || FinalCount <= 0 || NextReq.Regions.IsEmpty())
            {
                continue;
            }
            ++Spawn.RequestId;
            Spawn.PendingPopulationId = NextReq.Source == EBBBMonsterSpawnSource::Population && SpawnDef->bAvoidVisible
                ? NextReq.Regions[0].Id : NAME_None;
            Spawn.Source = NextReq.Source;
            Spawn.EventId = NextReq.EventId;
            Spawn.Reserved = FinalCount;
            Spawn.StartedAt = Now;
            Spawn.Accounted = 0;
            FBBBMonsterSpawnRequestLocalControlPacket Packet;
            Packet.OwnerId = State.InstanceId;
            Packet.Generation = State.Generation;
            Packet.Source = NextReq.Source;
            Packet.EventId = NextReq.EventId;
            Packet.InitialTargetPlayerId = NextReq.InitialTargetPlayerId;
            Packet.bAlertOnSpawn = NextReq.bAlertOnSpawn;
            Packet.RequestId = Spawn.RequestId;
            Packet.Definition = NextReq.Definition;
            const uint32 RootSeed = SpawnDef->Seed != 0 ? static_cast<uint32>(SpawnDef->Seed) : State.Seed;
            Packet.Seed = UBBBMonsterSpawnProcessor::RandomBits(RootSeed, Spawn.RequestId, static_cast<uint32>(NextReq.Source));
            Packet.Count = FinalCount;
            Packet.Regions = MoveTemp(NextReq.Regions);
            Packet.ExcludeRegions = State.ExcludeRegions;
            // 导演决定要来多少只 具体在哪儿出生由 SpawnProcessor 选点
            World->GetSubsystem<UBBBMassSubsystem>()->SubmitInput(Chunk.GetEntity(Index), MoveTemp(Packet));
            Reserved += FinalCount;
            State.Reason = TEXT("已提交刷怪请求");
        }
    });
}
