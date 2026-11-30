#include "BBBMonsterDirectorPresentationActor.h"
#include "GameFramework/PlayerState.h"
#include "BBBMonsterSpawnRegionPresentationActor.h"
#include "BBBMonsterDirectorModulePresentationActor.h"
#include "BBBMonsterSpawnPreparationSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Level.h"
#include "MassEntityConfigAsset.h"
#include "UObject/ObjectSaveContext.h"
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
    if (!Modules.IsEmpty() && !RuntimeDefinition)
    {
        TArray<TObjectPtr<UBBBMonsterDefinition>> Types;
        return Definition && EntityConfig && ReadModuleTypes(Types, Error);
    }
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
    TSet<FName> Seen;
    for (const ABBBMonsterSpawnRegionPresentationActor* Region : Regions)
    {
        if (!IsValid(Region) || Region->GetWorld() != GetWorld())
        {
            Error = TEXT("生成区域为空或不属于当前地图");
            return false;
        }
        const auto Config = Region->ReadDefinition();
        if (!Config.IsValid() || Seen.Contains(Config.Id))
        {
            Error = TEXT("生成区域标识重复或尺寸无效");
            return false;
        }
        if (Config.Role == EBBBMonsterSpawnRegionRole::Population
            && !Config.SpawnDefinitionOverride.IsValid() && !Definition->PopulationSpawnDefinition)
        {
            Error = FString::Printf(TEXT("固有区域 %s 缺少出生配置且导演未设置默认固有出生配置"), *Config.Id.ToString());
            return false;
        }
        Seen.Add(Config.Id);
    }
    for (const auto& Wave : Definition->EventWaves)
    {
        for (const FName Id : Wave.RegionIds)
        {
            if (!Seen.Contains(Id))
            {
                Error = FString::Printf(TEXT("预制波次 %s 缺少地图区域 %s"), *Wave.EventId.ToString(), *Id.ToString());
                return false;
            }
        }
    }
    Error.Reset();
    return true;
}

bool ABBBMonsterDirectorPresentationActor::ReadModuleTypes(TArray<TObjectPtr<UBBBMonsterDefinition>>& OutTypes, FString& Error) const
{
    OutTypes.Reset();
    TSet<FName> SeenNames;
    TSet<const ABBBMonsterDirectorModulePresentationActor*> BoundAreas;
    for (const ABBBMonsterDirectorModulePresentationActor* Module : Modules)
    {
        if (!IsValid(Module) || Module->GetWorld() != GetWorld() || SeenNames.Contains(Module->GetModuleId()))
        {
            Error = TEXT("导演模块缺失或在当前关卡内标识重复");
            return false;
        }
        SeenNames.Add(Module->GetModuleId());
        if (Module->Kind == EBBBMonsterDirectorModuleKind::PlacedMonster)
        {
            if (!Module->Monster || !Module->Monster->IsValid())
            {
                Error = FString::Printf(TEXT("预摆僵尸缺少有效种类 %s"), *Module->GetName());
                return false;
            }
            OutTypes.AddUnique(Module->Monster);
        }
        if (Module->Kind == EBBBMonsterDirectorModuleKind::Region)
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
                    OutTypes.AddUnique(Entry.Definition);
                    bHasWeight = true;
                }
            }
            if (!bHasWeight)
            {
                Error = FString::Printf(TEXT("区域名单缺少正权重种类 %s"), *Module->GetName());
                return false;
            }
        }
        if (Module->Kind == EBBBMonsterDirectorModuleKind::Trigger)
        {
            if (Module->Areas.IsEmpty() || Module->CountPerRound < 1 || Module->CountPerRound > 512
                || Module->RoundCount < 0 || Module->RoundCount > 1000
                || !FMath::IsFinite(Module->RoundInterval) || Module->RoundInterval < 0.5f)
            {
                Error = FString::Printf(TEXT("触发器区域或轮次配置无效 %s"), *Module->GetName());
                return false;
            }
            for (const ABBBMonsterDirectorModulePresentationActor* Area : Module->Areas)
            {
                if (!Area || !Modules.ContainsByPredicate([Area](const ABBBMonsterDirectorModulePresentationActor* Item) { return Item == Area; })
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
    Error.Reset();
    return !OutTypes.IsEmpty();
}

#if WITH_EDITOR
bool ABBBMonsterDirectorPresentationActor::BakeMonsterTypes(FString& Error)
{
    TArray<TObjectPtr<UBBBMonsterDefinition>> Types;
    if (!ReadModuleTypes(Types, Error))
    {
        return false;
    }
    BakedMonsterTypes = MoveTemp(Types);
    return true;
}

void ABBBMonsterDirectorPresentationActor::PreSave(FObjectPreSaveContext Context)
{
    Super::PreSave(Context);
    if (Modules.IsEmpty())
    {
        return;
    }

    FString Error;
    TArray<TObjectPtr<UBBBMonsterDefinition>> Types;
    if (!ReadModuleTypes(Types, Error) || (Context.IsCooking() && Types != BakedMonsterTypes))
    {
        UE_LOG(LogTemp, Error, TEXT("[BBBMonsterDirector] 无法保存烘焙结果 %s %s"), *GetPathName(), *Error);
        return;
    }
    if (!Context.IsCooking())
    {
        BakedMonsterTypes = MoveTemp(Types);
    }
}
#endif

bool ABBBMonsterDirectorPresentationActor::BuildModuleLayout(TArray<FBBBMonsterSpawnRegionDefinition>& OutRegions, FString& Error)
{
    RuntimeDefinition = DuplicateObject(Definition.Get(), this);
    RuntimeDefinition->bModuleLayout = true;
    RuntimeDefinition->EventWaves.Reset();
    RuntimeSpawnDefinitions.Reset();
    TSet<FName> EventAreas;
    for (const ABBBMonsterDirectorModulePresentationActor* Module : Modules)
    {
        if (Module->Kind != EBBBMonsterDirectorModuleKind::Trigger)
        {
            continue;
        }
        auto& Wave = RuntimeDefinition->EventWaves.AddDefaulted_GetRef();
        Wave.EventId = Module->GetModuleId();
        Wave.BatchCount = Module->CountPerRound;
        Wave.MaxAlive = RuntimeDefinition->WorldMaxAlive;
        Wave.Interval = Module->RoundInterval;
        Wave.Rounds = Module->RoundCount;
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
            ? DuplicateObject(Definition->DynamicHordeSpawnDefinition.Get(), this) : NewObject<UBBBMonsterSpawnDefinition>(this);
        RuntimeSpawnDefinitions.Add(Rules);
        auto* Pool = NewObject<UBBBMonsterSpawnPoolDefinition>(Rules);
        Rules->Pool = Pool;
        Rules->WorldMaxAlive = RuntimeDefinition->WorldMaxAlive;
        auto& Region = OutRegions.AddDefaulted_GetRef();
        Region.Id = Module->GetModuleId();
        Region.Module = Module;
        Region.Transform = Module->GetActorTransform();
        Region.Extent = Module->Bounds->GetUnscaledBoxExtent();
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
            Rules->MinPlayerDistance = 0.0f;
            Rules->MaxPlayerDistance = 0.0f;
            Rules->bAllowWithoutObservers = true;
            Rules->bRequirePath = false;
            Rules->bAvoidVisible = false;
            Rules->bRandomYaw = false;
            Rules->FixedYaw = Module->GetActorRotation().Yaw;
        }
        else
        {
            Pool->Entries = Module->Entries;
            Region.Role = EventAreas.Contains(Region.Id) ? EBBBMonsterSpawnRegionRole::Event : EBBBMonsterSpawnRegionRole::Ambient;
        }
        if (!Region.IsValid() || !Rules->Validate(Error))
        {
            Error = FString::Printf(TEXT("模块出生规则无效 %s %s"), *Module->GetName(), *Error);
            return false;
        }
    }
    return RuntimeDefinition->Validate(Error);
}

bool ABBBMonsterDirectorPresentationActor::EnsureEntity()
{
    if (!HasAuthority() || !GetWorld() || GetWorld()->GetNetMode() == NM_Client || !GetWorld()->IsGameWorld() || !EntityConfig)
    {
        return false;
    }
    UMassEntitySubsystem* Entities = GetWorld()->GetSubsystem<UMassEntitySubsystem>();
    if (Entities && Entities->GetEntityManager().IsEntityValid(Entity))
    {
        return true;
    }
    auto* Mass = GetWorld()->GetSubsystem<UBBBMassSubsystem>();
    if (!Mass)
    {
        return false;
    }
    FString Error;
    TArray<FBBBMonsterSpawnRegionDefinition> AuthoredRegions;
    if (!Modules.IsEmpty())
    {
        if (GetWorld()->GetSubsystem<UBBBMonsterSpawnPreparationSubsystem>()->IsBlocking())
        {
            return false;
        }
        if (!Definition || !BuildModuleLayout(AuthoredRegions, Error))
        {
            UE_LOG(LogTemp, Error, TEXT("[BBBMonsterDirector] %s %s"), *GetName(), *Error);
            return false;
        }
    }
    else if (!ValidateConfiguration(Error))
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
    Packet.Definition = RuntimeDefinition ? RuntimeDefinition.Get() : Definition.Get();
    Packet.Presentation = this;
    if (RuntimeDefinition)
    {
        Packet.Regions = MoveTemp(AuthoredRegions);
    }
    else
    {
        for (const ABBBMonsterSpawnRegionPresentationActor* Region : Regions)
        {
            Packet.Regions.Add(Region->ReadDefinition());
        }
    }
    Mass->SubmitInput(Entity, MoveTemp(Packet));
    return true;
}

void ABBBMonsterDirectorPresentationActor::BeginPlay()
{
    Super::BeginPlay();
    if (!Modules.IsEmpty())
    {
        auto* Preparation = GetWorld()->GetSubsystem<UBBBMonsterSpawnPreparationSubsystem>();
        TArray<TObjectPtr<UBBBMonsterDefinition>> Types;
        FString Error;
        if (!ReadModuleTypes(Types, Error) || Types != BakedMonsterTypes)
        {
            UE_LOG(LogTemp, Error, TEXT("[BBBMonsterDirector] 地图用怪清单未烘焙或已失效 %s %s"), *GetName(), *Error);
            Preparation->BeginPreparation({});
            return;
        }
        Preparation->OnReady.AddUObject(this, &ThisClass::StartPreparedLayout);
        Preparation->BeginPreparation(BakedMonsterTypes);
        return;
    }
    if (EnsureEntity() && bAutoStart)
    {
        StartDirector();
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
        Module->Arm(*this);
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
    const auto* Rules = RuntimeDefinition ? RuntimeDefinition.Get() : Definition.Get();
    if (!HasAuthority() || !Rules || !Rules->FindEventWave(EventId) || !EnsureEntity())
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
    FBBBMonsterDirectorStopEventWaveLocalControlPacket Packet;
    Packet.EventId = EventId;
    return HasAuthority() && SubmitInput(MoveTemp(Packet));
}

void ABBBMonsterDirectorPresentationActor::ReadExcludeRegions(TArray<FBBBMonsterSpawnRegionDefinition>& Result) const
{
    Result.Reset();
    for (const ABBBMonsterSpawnRegionPresentationActor* Region : Regions)
    {
        if (IsValid(Region))
        {
            const auto Def = Region->ReadDefinition();
            if (Def.IsValid() && Def.Role == EBBBMonsterSpawnRegionRole::BlockSpawn)
            {
                Result.Add(Def);
            }
        }
    }
}

bool ABBBMonsterDirectorPresentationActor::ReadRegionsByIds(const TArray<FName>& RegionIds, TArray<FBBBMonsterSpawnRegionDefinition>& Result) const
{
    Result.Reset();
    for (const ABBBMonsterSpawnRegionPresentationActor* Region : Regions)
    {
        if (IsValid(Region))
        {
            const auto Def = Region->ReadDefinition();
            if (Def.IsValid() && Def.Role != EBBBMonsterSpawnRegionRole::BlockSpawn && RegionIds.Contains(Def.Id))
            {
                Result.Add(Def);
            }
        }
    }
    return !Result.IsEmpty();
}
