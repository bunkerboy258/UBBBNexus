#include "BBBMonsterDirectorPresentationActor.h"
#include "GameFramework/PlayerState.h"
#include "BBBMonsterDirectorModulePresentationActor.h"
#include "BBBMonsterSpawnPreparationSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "MassEntityConfigAsset.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpawnDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpawnPoolDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Traits/BBBMonsterDirectorTrait.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDirectorDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterDirectorInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Director/BBBMonsterDirectorParseProcessor.h"

ABBBMonsterDirectorPresentationActor::ABBBMonsterDirectorPresentationActor()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DirectorRoot"));
}

bool ABBBMonsterDirectorPresentationActor::ValidateConfiguration(FString& Error) const
{
    if (!Definition || !EntityConfig || !Definition->Validate(Error))
    {
        Error = TEXT("导演定义或实体模板无效 ") + Error;
        return false;
    }
    if (EntityConfig->GetConfig().GetTraits().Num() != 1
        || !EntityConfig->GetConfig().FindTrait(UBBBMonsterDirectorTrait::StaticClass(), true))
    {
        Error = TEXT("导演实体模板必须仅装配导演 Trait");
        return false;
    }
    if (Modules.IsEmpty())
    {
        Error = TEXT("地图导演未登记任何预制模块");
        return false;
    }
    if (BakedMonsterTypes.IsEmpty())
    {
        Error = TEXT("地图导演缺少已烘焙的僵尸池初始化清单（请保存地图或执行编辑器烘焙）");
        return false;
    }
    TSet<FName> SeenIds;
    TSet<FName> SeenEvents;
    TSet<const ABBBMonsterDirectorModulePresentationActor*> BoundAreas;
    TArray<TObjectPtr<UBBBMonsterDefinition>> ExpectedTypes;
    for (const ABBBMonsterDirectorModulePresentationActor* Module : Modules)
    {
        if (!IsValid(Module) || Module->GetWorld() != GetWorld() || SeenIds.Contains(Module->GetModuleId()))
        {
            Error = TEXT("导演模块缺失或在当前关卡内标识重复");
            return false;
        }
        SeenIds.Add(Module->GetModuleId());
        if (Module->Kind == EBBBMonsterDirectorModuleKind::PlacedMonster)
        {
            if (!Module->Monster || !Module->Monster->IsValid())
            {
                Error = FString::Printf(TEXT("预摆僵尸缺少有效种类 %s"), *Module->GetName());
                return false;
            }
            ExpectedTypes.AddUnique(Module->Monster);
        }
        else if (Module->Kind == EBBBMonsterDirectorModuleKind::Region)
        {
            TSet<const UBBBMonsterDefinition*> SeenTypes;
            bool bHasWeight = false;
            for (const auto& Entry : Module->Entries)
            {
                if (!Entry.Definition || !Entry.Definition->IsValid() || !FMath::IsFinite(Entry.Weight)
                    || Entry.Weight < 0.0f || SeenTypes.Contains(Entry.Definition.Get()))
                {
                    Error = FString::Printf(TEXT("区域名单含无效或重复种类 %s"), *Module->GetName());
                    return false;
                }
                SeenTypes.Add(Entry.Definition.Get());
                if (Entry.Weight > 0.0f)
                {
                    ExpectedTypes.AddUnique(Entry.Definition);
                    bHasWeight = true;
                }
            }
            if (!bHasWeight)
            {
                Error = FString::Printf(TEXT("区域名单缺少正权重种类 %s"), *Module->GetName());
                return false;
            }
        }
        else if (Module->Kind == EBBBMonsterDirectorModuleKind::Trigger)
        {
            const FName TriggerEventId = Module->GetEventId();
            if (TriggerEventId.IsNone() || SeenEvents.Contains(TriggerEventId))
            {
                Error = FString::Printf(TEXT("触发器事件标识为空或重复 %s"), *Module->GetName());
                return false;
            }
            SeenEvents.Add(TriggerEventId);
            if (Module->Areas.IsEmpty() || Module->CountPerRound < 1 || Module->CountPerRound > 512
                || Module->RoundCount < 0 || Module->RoundCount > 1000
                || !FMath::IsFinite(Module->RoundInterval) || Module->RoundInterval < 0.5f)
            {
                Error = FString::Printf(TEXT("触发器区域或轮次配置无效 %s"), *Module->GetName());
                return false;
            }
            for (const ABBBMonsterDirectorModulePresentationActor* Area : Module->Areas)
            {
                if (!IsValid(Area) || !Modules.Contains(Area)
                    || Area->Kind != EBBBMonsterDirectorModuleKind::Region
                    || BoundAreas.Contains(Area))
                {
                    Error = FString::Printf(TEXT("触发器引用了无效或重复绑定的区域 %s"), *Module->GetName());
                    return false;
                }
                BoundAreas.Add(Area);
            }
        }
    }
    if (ExpectedTypes.IsEmpty() || ExpectedTypes != BakedMonsterTypes)
    {
        Error = TEXT("烘焙僵尸类型清单与当前地图模块不一致，需要重新保存地图烘焙");
        return false;
    }
    Error.Reset();
    return true;
}

bool ABBBMonsterDirectorPresentationActor::HasEventWave(const FName EventId) const
{
    if (EventId.IsNone())
    {
        return false;
    }
    if (RuntimeDefinition && RuntimeDefinition->FindEventWave(EventId))
    {
        return true;
    }
    if (BakedEventWaves.ContainsByPredicate([EventId](const FBBBMonsterDirectorEventWaveDefinition& Wave)
    {
        return Wave.EventId == EventId;
    }))
    {
        return true;
    }
    return Modules.ContainsByPredicate([EventId](const ABBBMonsterDirectorModulePresentationActor* Module)
    {
        return IsValid(Module) && Module->Kind == EBBBMonsterDirectorModuleKind::Trigger && Module->GetEventId() == EventId;
    });
}

bool ABBBMonsterDirectorPresentationActor::BuildModuleLayout(TArray<FBBBMonsterSpawnRegionDefinition>& OutRegions, FString& Error)
{
    if (!ValidateConfiguration(Error))
    {
        return false;
    }
    RuntimeDefinition = DuplicateObject(Definition.Get(), this);
    RuntimeDefinition->EventWaves.Reset();
    RuntimeSpawnDefinitions.Reset();
    OutRegions.Reset();

    const FBox& CoveredRoadBounds = RuntimeDefinition->CoveredRoadPopulationBounds;
    if (CoveredRoadBounds.IsValid && RuntimeDefinition->DynamicHordeSpawnDefinition)
    {
        auto* Rules = DuplicateObject(RuntimeDefinition->DynamicHordeSpawnDefinition.Get(), this);
        Rules->CoveredSpawnBounds = CoveredRoadBounds;
        RuntimeDefinition->DynamicHordeSpawnDefinition = Rules;
    }

    const bool bHasSanctuary = Definition->SpawnExclusionExtent.GetMin() > 0.0;
    const FBox SanctuaryBounds = FBox::BuildAABB(Definition->SpawnExclusionCenter, Definition->SpawnExclusionExtent);
    if (bHasSanctuary)
    {
        auto& Sanctuary = OutRegions.AddDefaulted_GetRef();
        Sanctuary.Id = TEXT("DirectorSpawnExclusion");
        Sanctuary.Role = EBBBMonsterSpawnRegionRole::BlockSpawn;
        Sanctuary.Transform = FTransform(Definition->SpawnExclusionCenter);
        Sanctuary.Extent = Definition->SpawnExclusionExtent;
    }

    TSet<FName> EventAreas;
    for (const ABBBMonsterDirectorModulePresentationActor* Module : Modules)
    {
        if (Module->Kind != EBBBMonsterDirectorModuleKind::Trigger)
        {
            continue;
        }
        auto& Wave = RuntimeDefinition->EventWaves.AddDefaulted_GetRef();
        Wave.EventId = Module->GetEventId();
        Wave.BatchCount = Module->CountPerRound;
        Wave.MaxAlive = RuntimeDefinition->WorldMaxAlive;
        Wave.Interval = Module->RoundInterval;
        Wave.Rounds = Module->RoundCount;
        Wave.bAlertOnSpawn = Module->bHordeAutoTarget;
        for (const ABBBMonsterDirectorModulePresentationActor* Area : Module->Areas)
        {
            Wave.RegionIds.Add(Area->GetModuleId());
            EventAreas.Add(Area->GetModuleId());
        }
    }

    for (ABBBMonsterDirectorModulePresentationActor* Module : Modules)
    {
        if (Module->Kind == EBBBMonsterDirectorModuleKind::Trigger)
        {
            continue;
        }
        auto* Rules = Definition->DynamicHordeSpawnDefinition
            ? DuplicateObject(Definition->DynamicHordeSpawnDefinition.Get(), this)
            : NewObject<UBBBMonsterSpawnDefinition>(this);
        RuntimeSpawnDefinitions.Add(Rules);
        Rules->CoveredSpawnBounds = CoveredRoadBounds;
        auto* Pool = NewObject<UBBBMonsterSpawnPoolDefinition>(Rules);
        Rules->Pool = Pool;
        Rules->WorldMaxAlive = RuntimeDefinition->WorldMaxAlive;

        auto& Region = OutRegions.AddDefaulted_GetRef();
        Region.Id = Module->GetModuleId();
        Region.Module = Module;
        Region.Transform = Module->GetActorTransform();
        Region.Extent = Module->Bounds->GetUnscaledBoxExtent();
        Region.bAlertOnSpawn = Module->bAlertOnSpawn;
        Region.SpawnDefinitionOverride = Rules;
        if (Module->Kind == EBBBMonsterDirectorModuleKind::PlacedMonster)
        {
            Pool->Entries.AddDefaulted_GetRef().Definition = Module->Monster;
            Region.Role = EBBBMonsterSpawnRegionRole::Placed;
            Region.Shape = EBBBMonsterSpawnRegionShape::Point;
            Region.Extent = FVector(1.0, 1.0, Rules->GroundTraceDistance);
            Region.Transform = FTransform(FRotator(0.0, Module->GetActorRotation().Yaw, 0.0), Module->GetActorLocation());
            Region.PopulationCount = 1;
            Rules->CandidateCount = 1;
            const FBox& OpeningBounds = RuntimeDefinition->OpeningPlacementBounds;
            const bool bOpeningPlacement = OpeningBounds.IsValid && OpeningBounds.IsInsideOrOn(Module->GetActorLocation());
            const bool bHiddenPlacement = RuntimeDefinition->bStreamHiddenPlacements && !bOpeningPlacement;
            Rules->bAvoidVisible = bHiddenPlacement;
            if (!bHiddenPlacement)
            {
                Rules->MinPlayerDistance = 0.0f;
            }
            Rules->MaxPlayerDistance = 0.0f;
            Rules->bAllowWithoutObservers = !bHiddenPlacement;
            Rules->bRequirePath = bHiddenPlacement;
            Rules->bRandomYaw = false;
            Rules->FixedYaw = Module->GetActorRotation().Yaw;
        }
        else
        {
            Pool->Entries = Module->Entries;
            if (Definition->MixedPoolSpecialWeightScale != 1.0f &&
                Pool->Entries.ContainsByPredicate([](const auto& Entry)
                {
                    return Entry.Definition && !Entry.Definition->Special && Entry.Weight > 0.0f;
                }))
            {
                for (auto& Entry : Pool->Entries)
                {
                    if (Entry.Definition && Entry.Definition->Special)
                    {
                        Entry.Weight *= Definition->MixedPoolSpecialWeightScale;
                    }
                }
            }
            if (EventAreas.Contains(Region.Id))
            {
                Region.Role = EBBBMonsterSpawnRegionRole::Event;
            }
            else if (Module->PopulationCount > 0)
            {
                Region.Role = EBBBMonsterSpawnRegionRole::Population;
                Region.PopulationCount = FMath::Clamp(FMath::RoundToInt(Module->PopulationCount * Definition->ScenePopulationScale), 1, 512);
            }
            else
            {
                Region.Role = EBBBMonsterSpawnRegionRole::Ambient;
            }
        }
        if ((Region.Role == EBBBMonsterSpawnRegionRole::Population || Region.Role == EBBBMonsterSpawnRegionRole::Placed)
            && RuntimeDefinition->CoveredRoadActivationDistance > 0.0f && CoveredRoadBounds.IsValid
            && CoveredRoadBounds.IsInsideOrOn(Region.Transform.GetLocation()))
        {
            Region.ActivationRadius = RuntimeDefinition->CoveredRoadActivationDistance;
            Region.bUseLocalNavigationAnchor = true;
            Region.bAlertOnSpawn = false;
            Rules->bAvoidVisible = true;
            Rules->bRequirePath = true;
            Rules->MinPlayerDistance = FMath::Max(Rules->MinPlayerDistance, 4000.0f);
            Rules->MaxPlayerDistance = Region.ActivationRadius + 2500.0f;
            Rules->MinSpacing = FMath::Max(Rules->MinSpacing, 200.0f);
            Rules->CandidateCount = FMath::Min(Rules->CandidateCount, 64);
        }
        // 完全落在禁止区域内的点不参加排队 避免反复在同一个位置尝试
        if (bHasSanctuary && (Region.Role == EBBBMonsterSpawnRegionRole::Population || Region.Role == EBBBMonsterSpawnRegionRole::Placed))
        {
            const FBox Bounds = FBox(-Region.Extent, Region.Extent).TransformBy(Region.Transform);
            if (SanctuaryBounds.IsInsideOrOn(Bounds.Min) && SanctuaryBounds.IsInsideOrOn(Bounds.Max))
            {
                OutRegions.Pop();
                continue;
            }
        }
        if (!Region.IsValid() || !Rules->Validate(Error))
        {
            Error = FString::Printf(TEXT("模块出生规则无效 %s %s"), *Module->GetName(), *Error);
            return false;
        }
    }
    return RuntimeDefinition->Validate(Error);
}

void ABBBMonsterDirectorPresentationActor::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    UWorld* World = GetWorld();
    if (!World || !World->IsGameWorld())
    {
        return;
    }
    auto* Preparation = World->GetSubsystem<UBBBMonsterSpawnPreparationSubsystem>();
    if (!Preparation)
    {
        return;
    }
    FString Error;
    if (!ValidateConfiguration(Error))
    {
        UE_LOG(LogTemp, Error, TEXT("[BBBMonsterDirector] 地图预加载校验失败，拒绝初始化僵尸池 %s: %s"), *GetName(), *Error);
        Preparation->InitializePool({});
        return;
    }
    // 在 BeginPlay 之前把地图需要的小怪类型交给当前世界准备
    Preparation->InitializePool(BakedMonsterTypes);
}

bool ABBBMonsterDirectorPresentationActor::EnsureEntity()
{
    if (!HasAuthority() || !GetWorld() || GetWorld()->GetNetMode() == NM_Client || !GetWorld()->IsGameWorld() || !EntityConfig)
    {
        return false;
    }
    UMassEntitySubsystem* Entities = GetWorld()->GetSubsystem<UMassEntitySubsystem>();
    // 导演 Actor 是地图入口 调度状态存在实体上 已有有效实体就复用
    if (Entities && Entities->GetEntityManager().IsEntityValid(Entity))
    {
        return true;
    }
    auto* Preparation = GetWorld()->GetSubsystem<UBBBMonsterSpawnPreparationSubsystem>();
    if (!Preparation || Preparation->IsBlocking())
    {
        return false;
    }
    auto* Mass = GetWorld()->GetSubsystem<UBBBMassSubsystem>();
    if (!Mass)
    {
        return false;
    }
    FString Error;
    TArray<FBBBMonsterSpawnRegionDefinition> AuthoredRegions;
    if (!BuildModuleLayout(AuthoredRegions, Error))
    {
        UE_LOG(LogTemp, Error, TEXT("[BBBMonsterDirector] %s %s"), *GetName(), *Error);
        return false;
    }
    Entity = Mass->CreateEntity(*EntityConfig);
    if (!Entity.IsSet())
    {
        return false;
    }
    FBBBMonsterDirectorInitializeLocalControlPacket Packet;
    Packet.InstanceId = FGuid::NewGuid();
    Packet.Seed = static_cast<uint32>(FMath::Rand()) | 1u;
    Packet.Definition = RuntimeDefinition.Get();
    Packet.Presentation = this;
    Packet.Regions = MoveTemp(AuthoredRegions);
    Mass->SubmitInput(Entity, MoveTemp(Packet));
    return true;
}

void ABBBMonsterDirectorPresentationActor::BeginPlay()
{
    Super::BeginPlay();
    if (!HasAuthority() || !bAutoStart)
    {
        return;
    }
    auto* Preparation = GetWorld()->GetSubsystem<UBBBMonsterSpawnPreparationSubsystem>();
    if (!Preparation)
    {
        return;
    }
    if (Preparation->IsInitialized())
    {
        StartPreparedLayout();
    }
    else if (Preparation->GetFailure().IsEmpty())
    {
        Preparation->OnReady.AddUObject(this, &ThisClass::StartPreparedLayout);
    }
}

void ABBBMonsterDirectorPresentationActor::StartPreparedLayout()
{
    if (HasAuthority() && bAutoStart)
    {
        StartDirector();
    }
}

void ABBBMonsterDirectorPresentationActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (auto* Preparation = GetWorld() ? GetWorld()->GetSubsystem<UBBBMonsterSpawnPreparationSubsystem>() : nullptr)
    {
        Preparation->OnReady.RemoveAll(this);
    }
    if (auto* Mass = GetWorld() ? GetWorld()->GetSubsystem<UBBBMassSubsystem>() : nullptr)
    {
        Mass->DestroyEntity(Entity);
    }
    Entity.Reset();
    Super::EndPlay(EndPlayReason);
}

FBBBMonsterDirectorStatus ABBBMonsterDirectorPresentationActor::ReadStatus() const
{
    FBBBMonsterDirectorStatus Result;
    if (GetWorld())
    {
        UBBBMonsterDirectorParseProcessor::Query(*GetWorld(), Entity, Result);
    }
    if (!Result.InstanceId.IsValid())
    {
        ValidateConfiguration(Result.Reason);
    }
    return Result;
}

bool ABBBMonsterDirectorPresentationActor::StartDirector()
{
    if (!HasAuthority() || !SubmitInput(FBBBMonsterDirectorStartLocalControlPacket()))
    {
        return false;
    }
    for (ABBBMonsterDirectorModulePresentationActor* Module : Modules)
    {
        if (IsValid(Module))
        {
            Module->Arm(*this);
        }
    }
    return true;
}

bool ABBBMonsterDirectorPresentationActor::StopDirector()
{
    return HasAuthority() && SubmitInput(FBBBMonsterDirectorStopLocalControlPacket());
}

bool ABBBMonsterDirectorPresentationActor::SetDynamicHordePaused(const bool bPaused)
{
    FBBBMonsterDirectorSetDynamicHordePausedLocalControlPacket Packet;
    Packet.bPaused = bPaused;
    return HasAuthority() && SubmitInput(MoveTemp(Packet));
}

bool ABBBMonsterDirectorPresentationActor::TriggerEventWave(const FName EventId, APlayerState* InitialTarget)
{
    if (!HasAuthority() || !HasEventWave(EventId) || !EnsureEntity())
    {
        return false;
    }
    if (InitialTarget && (!IsValid(InitialTarget) || InitialTarget->GetWorld() != GetWorld() || InitialTarget->GetPlayerId() < 0))
    {
        return false;
    }
    FBBBMonsterDirectorTriggerEventWaveLocalControlPacket Packet;
    const auto& Manager = GetWorld()->GetSubsystem<UMassEntitySubsystem>()->GetEntityManager();
    const auto* Input = Manager.GetFragmentDataPtr<FBBBMonsterDirectorInputFragment>(Entity);
    if (Input && Input->TriggerEventWave.bActive)
    {
        Packet = Input->TriggerEventWave.Packet;
    }
    Packet.Events.FindOrAdd(EventId, InitialTarget ? InitialTarget->GetPlayerId() : INDEX_NONE);
    return SubmitInput(MoveTemp(Packet));
}

bool ABBBMonsterDirectorPresentationActor::StopEventWave(const FName EventId)
{
    if (!HasAuthority() || !EnsureEntity())
    {
        return false;
    }
    FBBBMonsterDirectorStopEventWaveLocalControlPacket Packet;
    const auto& Manager = GetWorld()->GetSubsystem<UMassEntitySubsystem>()->GetEntityManager();
    const auto* Input = Manager.GetFragmentDataPtr<FBBBMonsterDirectorInputFragment>(Entity);
    if (Input && Input->StopEventWave.bActive)
    {
        Packet = Input->StopEventWave.Packet;
    }
    Packet.EventIds.Add(EventId);
    return SubmitInput(MoveTemp(Packet));
}
