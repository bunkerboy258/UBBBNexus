#include "BBBMonsterSpawnPreparationSubsystem.h"
#include "BBBMonsterBloodPresentationSubsystem.h"
#include "BBBMonsterCrowdPresentationSubsystem.h"
#include "BBBMonsterGibPresentationSubsystem.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "MassEntityConfigAsset.h"
#include "Misc/App.h"
#include "RHI.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterGoreDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"

bool UBBBMonsterSpawnPreparationSubsystem::BeginPreparation(const TArray<TObjectPtr<UBBBMonsterDefinition>>& Definitions)
{
    if (bRequested)
    {
        return Types == Definitions && Failure.IsEmpty();
    }

    bRequested = true;
    Types = Definitions;
    RequestedAt = FPlatformTime::Seconds();
    if (Types.IsEmpty())
    {
        Reject(TEXT("关卡缺少已烘焙的僵尸类型"));
        return false;
    }

    return true;
}

bool UBBBMonsterSpawnPreparationSubsystem::Allows(const UBBBMonsterDefinition& Definition) const
{
    return !bRequested || Types.ContainsByPredicate([&Definition](const UBBBMonsterDefinition* Item)
    {
        return Item == &Definition;
    });
}

bool UBBBMonsterSpawnPreparationSubsystem::IsTickable() const
{
    return Super::IsTickable() && IsBlocking() && Failure.IsEmpty();
}

TStatId UBBBMonsterSpawnPreparationSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UBBBMonsterSpawnPreparationSubsystem, STATGROUP_Tickables);
}

void UBBBMonsterSpawnPreparationSubsystem::Reject(const FString& Reason)
{
    Failure = Reason;
    UE_LOG(LogTemp, Error, TEXT("[BBBMonsterPreparation] %s %s"), *GetPathNameSafe(GetWorld()), *Reason);
}

void UBBBMonsterSpawnPreparationSubsystem::Tick(float DeltaSeconds)
{
    UWorld* World = GetWorld();
    const bool bHasRendering = World->GetNetMode() != NM_DedicatedServer && FApp::CanEverRender() && !GUsingNullRHI;
    auto* Gibs = World->GetSubsystem<UBBBMonsterGibPresentationSubsystem>();
    auto* Blood = World->GetSubsystem<UBBBMonsterBloodPresentationSubsystem>();
    if (FPlatformTime::Seconds() - RequestedAt > 30.0)
    {
        Reject(FString::Printf(TEXT("准备超时 已准备类型 %d/%d"), NextType, Types.Num()));
        return;
    }

    if (Types.IsValidIndex(NextType))
    {
        const auto* Monster = Types[NextType].Get();
        const auto* Presentation = Monster ? Monster->Presentation.Get() : nullptr;
        if (!Monster || !Monster->IsValid() || !Presentation || !Presentation->IsValid()
            || !Presentation->Gore || !Presentation->Gore->Body
            || !Monster->EntityConfig->GetOrCreateEntityTemplate(*World).IsValid())
        {
            Reject(FString::Printf(TEXT("无效的僵尸配置 %s"), *GetPathNameSafe(Monster)));
            return;
        }

        if (bHasRendering)
        {
            auto& Body = *Presentation->Gore->Body;
            if (Body.IsCompiling() || !Body.GetResourceForRendering())
            {
                return;
            }

            World->GetSubsystem<UBBBMonsterCrowdPresentationSubsystem>()->Prewarm(Body);
            Gibs->Prepare(*Presentation);
            if (Presentation->Blood)
            {
                Blood->Prepare(*Presentation->Blood);
            }
        }

        ++NextType;
    }

    if (bHasRendering)
    {
        Gibs->AdvancePresentation(World->GetTimeSeconds());
        Blood->AdvancePresentation(DeltaSeconds);
        if (!Gibs->HasPreparedSlots() || !Blood->HasPreparedSlots())
        {
            return;
        }
    }

    if (NextType == Types.Num())
    {
        bReady = true;
        OnReady.Broadcast();
    }
}
