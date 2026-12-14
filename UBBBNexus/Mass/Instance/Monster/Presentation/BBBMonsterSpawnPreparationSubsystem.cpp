#include "BBBMonsterSpawnPreparationSubsystem.h"
#include "BBBMonsterBloodPresentationSubsystem.h"
#include "BBBMonsterCrowdPresentationSubsystem.h"
#include "BBBMonsterGibPresentationSubsystem.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "MassEntityConfigAsset.h"
#include "Misc/App.h"
#include "RHI.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterGoreDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"

bool UBBBMonsterSpawnPreparationSubsystem::InitializePool(const TArray<TObjectPtr<UBBBMonsterDefinition>>& Definitions)
{
    if (bRequested)
    {
        return Types == Definitions && Failure.IsEmpty();
    }

    bRequested = true;
    bInitialized = false;
    NextType = 0;
    Failure.Reset();
    Types = Definitions;
    RequestedAt = FPlatformTime::Seconds();

    if (Types.IsEmpty())
    {
        Reject(TEXT("关卡缺少编辑器导演烘焙的僵尸类型清单"));
        return false;
    }
    // 类型编号用一个字节传输 先检查整张表能不能放下
    if (Types.Num() > MAX_uint8)
    {
        Reject(FString::Printf(TEXT("关卡僵尸类型数 %d 超过单字节索引上限 %d"), Types.Num(), static_cast<int32>(MAX_uint8)));
        return false;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        Reject(TEXT("预加载阶段缺少有效世界"));
        return false;
    }

    // 先检查本关需要的类型并准备实体模板 显示资源还没就绪时留到后面继续
    TSet<const UBBBMonsterDefinition*> Seen;
    for (const TObjectPtr<UBBBMonsterDefinition>& Entry : Types)
    {
        const auto* Monster = Entry.Get();
        const auto* Presentation = Monster ? Monster->Presentation.Get() : nullptr;
        if (!Monster || Seen.Contains(Monster) || !Monster->IsValid() || !Presentation || !Presentation->IsValid()
            || !Presentation->Gore || !Presentation->Gore->Body
            || !Monster->EntityConfig || !Monster->EntityConfig->GetOrCreateEntityTemplate(*World).IsValid())
        {
            Reject(FString::Printf(TEXT("预加载遇到无效或重复的僵尸配置 %s"), *GetPathNameSafe(Monster)));
            return false;
        }
        Seen.Add(Monster);
    }

    TryPrepareRemaining(*World, 0.016f);
    return Failure.IsEmpty();
}

bool UBBBMonsterSpawnPreparationSubsystem::Allows(const UBBBMonsterDefinition& Definition) const
{
    return bInitialized && Failure.IsEmpty() && FindTypeIndex(Definition) != INDEX_NONE;
}

int32 UBBBMonsterSpawnPreparationSubsystem::FindTypeIndex(const UBBBMonsterDefinition& Definition) const
{
    if (!bInitialized || !Failure.IsEmpty())
    {
        return INDEX_NONE;
    }
    for (int32 Index = 0; Index < Types.Num(); ++Index)
    {
        if (Types[Index].Get() == &Definition)
        {
            return Index;
        }
    }
    return INDEX_NONE;
}

UBBBMonsterDefinition* UBBBMonsterSpawnPreparationSubsystem::ResolveType(const uint8 TypeIndex) const
{
    if (!bInitialized || !Failure.IsEmpty() || !Types.IsValidIndex(TypeIndex))
    {
        return nullptr;
    }
    return Types[TypeIndex].Get();
}

bool UBBBMonsterSpawnPreparationSubsystem::CreateMonsters(const UBBBMonsterDefinition& Definition, const int32 Count,
    const FConstStructView SpawnData, const TSubclassOf<UMassProcessor> Initializer, TArray<FMassEntityHandle>& OutCreated)
{
    OutCreated.Reset();
    if (!Allows(Definition))
    {
        UE_LOG(LogTemp, Error, TEXT("[BBBMonsterPool] 拒绝创建未初始化的僵尸类型 %s（Initialized=%d Failure=%s）"),
            *Definition.GetPathName(), bInitialized ? 1 : 0, *Failure);
        return false;
    }
    UWorld* World = GetWorld();
    auto* Mass = World ? World->GetSubsystem<UBBBMassSubsystem>() : nullptr;
    if (!Mass || !Definition.EntityConfig)
    {
        return false;
    }
    return Mass->CreateMonsterEntitiesInternal(*Definition.EntityConfig, Count, SpawnData, Initializer, OutCreated);
}

FMassEntityHandle UBBBMonsterSpawnPreparationSubsystem::CreateMirrorMonster(const uint8 TypeIndex,
    const UBBBMonsterDefinition*& OutDefinition)
{
    OutDefinition = ResolveType(TypeIndex);
    if (!OutDefinition || !OutDefinition->EntityConfig)
    {
        UE_LOG(LogTemp, Error, TEXT("[BBBMonsterPool] 拒绝镜像创建未初始化的僵尸索引 %u（Initialized=%d Types=%d Failure=%s）"),
            static_cast<uint32>(TypeIndex), bInitialized ? 1 : 0, Types.Num(), *Failure);
        return {};
    }
    UWorld* World = GetWorld();
    auto* Mass = World ? World->GetSubsystem<UBBBMassSubsystem>() : nullptr;
    if (!Mass)
    {
        return {};
    }
    return Mass->CreateMonsterEntityInternal(*OutDefinition->EntityConfig);
}

bool UBBBMonsterSpawnPreparationSubsystem::IsTickable() const
{
    return Super::IsTickable() && bRequested && !bInitialized && Failure.IsEmpty();
}

TStatId UBBBMonsterSpawnPreparationSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UBBBMonsterSpawnPreparationSubsystem, STATGROUP_Tickables);
}

void UBBBMonsterSpawnPreparationSubsystem::Reject(const FString& Reason)
{
    Failure = Reason;
    bInitialized = false;
    UE_LOG(LogTemp, Error, TEXT("[BBBMonsterPool] %s %s"), *GetPathNameSafe(GetWorld()), *Reason);
}

bool UBBBMonsterSpawnPreparationSubsystem::TryPrepareRemaining(UWorld& World, const float DeltaSeconds)
{
    const bool bHasRendering = World.GetNetMode() != NM_DedicatedServer && FApp::CanEverRender() && !GUsingNullRHI;
    auto* Crowd = bHasRendering ? World.GetSubsystem<UBBBMonsterCrowdPresentationSubsystem>() : nullptr;
    auto* Gibs = bHasRendering ? World.GetSubsystem<UBBBMonsterGibPresentationSubsystem>() : nullptr;
    auto* Blood = bHasRendering ? World.GetSubsystem<UBBBMonsterBloodPresentationSubsystem>() : nullptr;

    while (Types.IsValidIndex(NextType))
    {
        const auto* Monster = Types[NextType].Get();
        const auto* Presentation = Monster ? Monster->Presentation.Get() : nullptr;
        if (bHasRendering && Presentation && Presentation->Gore && Presentation->Gore->Body)
        {
            auto& Body = *Presentation->Gore->Body;
            if (Body.IsCompiling() || !Body.GetResourceForRendering())
            {
                return false;
            }
            if (Crowd)
            {
                Crowd->Prewarm(Body);
            }
            if (Gibs)
            {
                Gibs->Prepare(*Presentation);
            }
            if (Blood && Presentation->Blood)
            {
                Blood->Prepare(*Presentation->Blood);
            }
        }
        ++NextType;
    }

    if (bHasRendering && Gibs && Blood)
    {
        for (int32 Step = 0; Step < 8 && (!Gibs->HasPreparedSlots() || !Blood->HasPreparedSlots()); ++Step)
        {
            Gibs->AdvancePresentation(World.GetTimeSeconds());
            Blood->AdvancePresentation(DeltaSeconds);
        }
        if (!Gibs->HasPreparedSlots() || !Blood->HasPreparedSlots())
        {
            return false;
        }
    }

    bInitialized = true;
    OnReady.Broadcast();
    return true;
}

void UBBBMonsterSpawnPreparationSubsystem::Tick(const float DeltaSeconds)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }
    if (FPlatformTime::Seconds() - RequestedAt > 30.0)
    {
        Reject(FString::Printf(TEXT("预加载等待渲染资源超时 已准备类型 %d/%d"), NextType, Types.Num()));
        return;
    }
    TryPrepareRemaining(*World, DeltaSeconds);
}
