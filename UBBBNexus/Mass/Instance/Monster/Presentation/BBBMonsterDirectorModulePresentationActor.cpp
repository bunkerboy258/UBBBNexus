#include "BBBMonsterDirectorModulePresentationActor.h"
#include "BBBMonsterDirectorBillboardComponent.h"
#include "BBBMonsterDirectorPresentationActor.h"
#include "Components/BoxComponent.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"

ABBBMonsterDirectorModulePresentationActor::ABBBMonsterDirectorModulePresentationActor()
{
    PrimaryActorTick.bCanEverTick = false;
    Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("DirectorBounds"));
    SetRootComponent(Bounds);
    Bounds->InitBoxExtent(FVector(350.0, 350.0, 200.0));
    Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Bounds->SetCollisionResponseToAllChannels(ECR_Ignore);
    Bounds->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Bounds->SetGenerateOverlapEvents(true);
    Bounds->SetCanEverAffectNavigation(false);
    Bounds->SetHiddenInGame(true);
    Bounds->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnEntered);

#if WITH_EDITORONLY_DATA
    EditorIcon = CreateEditorOnlyDefaultSubobject<UBBBMonsterDirectorBillboardComponent>(TEXT("DirectorIcon"));
    if (EditorIcon)
    {
        EditorIcon->SetupAttachment(Bounds);
        EditorIcon->bIsScreenSizeScaled = true;
        EditorIcon->SetIsVisualizationComponent(true);
    }
#endif
}

void ABBBMonsterDirectorModulePresentationActor::Arm(ABBBMonsterDirectorPresentationActor& OwnerDirector)
{
    if (HasAuthority() && Kind == EBBBMonsterDirectorModuleKind::Trigger)
    {
        Director = &OwnerDirector;
        Bounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    }
}

void ABBBMonsterDirectorModulePresentationActor::OnEntered(UPrimitiveComponent*, AActor* Other,
    UPrimitiveComponent*, int32, bool, const FHitResult&)
{
    const auto* Player = Cast<ABBBCharacter>(Other);
    if (Director.IsValid() && Player && Player->IsPlayerControlled()
        && Player->GetLifePhase() == EBBBCharacterLifePhase::Alive
        && Director->TriggerEventWave(GetEventId(), Player->GetPlayerState()))
    {
        // 确认导演接受了事件后再关闭触发区 防止多人先后进入重复触发
        Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
}
