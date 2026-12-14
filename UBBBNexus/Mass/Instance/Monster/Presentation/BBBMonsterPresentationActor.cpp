#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterPresentationActor.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/SceneComponent.h"
#include "BBBMonsterPhysicalAnimationComponent.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterHitReactionComponent.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterPresentationComponent.h"
#include "BBBMonsterSoundPresentationComponent.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "BBBMonsterBloodPresentationSubsystem.h"
#include "BBBMonsterGibPresentationSubsystem.h"
#include "BBBMonsterGorePresentationComponent.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterGoreDefinition.h"

ABBBMonsterPresentationActor::ABBBMonsterPresentationActor(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = false;
    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("MonsterRoot"));
    SetRootComponent(Root);
    MonsterMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MonsterMesh"));
    MonsterMesh->BodyInstance.SetOverrideIterationCounts(true);
    MonsterMesh->BodyInstance.SetPositionSolverIterationCount(8);
    MonsterMesh->BodyInstance.SetVelocitySolverIterationCount(2);
    MonsterMesh->BodyInstance.SetProjectionSolverIterationCount(2);
    MonsterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MonsterMesh->SetCanEverAffectNavigation(false);
    MonsterMesh->SetGenerateOverlapEvents(false);
    MonsterMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    // 高精度身体会不断改变姿势 这里关闭不需要的额外渲染开销
    MonsterMesh->SetVisibleInRayTracing(false);
    MonsterMesh->bAffectDistanceFieldLighting = false;
    MonsterMesh->bAffectDynamicIndirectLighting = false;
    MonsterMesh->bEnableUpdateRateOptimizations = true;
    MonsterMesh->bSkipKinematicUpdateWhenInterpolating = true;
    MonsterMesh->bSkipBoundsUpdateWhenInterpolating = true;
    MonsterMesh->SetupAttachment(Root);
    MonsterMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
    MonsterPresentation = CreateDefaultSubobject<UBBBMonsterPresentationComponent>(TEXT("MonsterPresentation"));
    Gore = CreateDefaultSubobject<UBBBMonsterGorePresentationComponent>(TEXT("MonsterGore"));
    PhysicalAnimation = CreateDefaultSubobject<UBBBMonsterPhysicalAnimationComponent>(TEXT("MonsterPhysicalAnimation"));
    PhysicalAnimation->PrimaryComponentTick.bStartWithTickEnabled = false;
    HitReaction = CreateDefaultSubobject<UBBBMonsterHitReactionComponent>(TEXT("MonsterHitReaction"));
    SoundPresentation = CreateDefaultSubobject<UBBBMonsterSoundPresentationComponent>(TEXT("MonsterSoundPresentation"));
    SoundPresentation->SetupAttachment(Root);
    ContactAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("MonsterContactAudio"));
    ContactAudio->SetupAttachment(Root);
    ContactAudio->bAutoActivate = false;
    ContactAudio->bAutoDestroy = false;
    ContactAudio->bStopWhenOwnerDestroyed = true;
    ContactAudio->bCanPlayMultipleInstances = false;
    ContactAudio->PrimaryComponentTick.bCanEverTick = false;
}

bool ABBBMonsterPresentationActor::ConfigurePresentation(const UBBBMonsterPresentationDefinition* Settings)
{
    if (!Settings)
    {
        return false;
    }
    if (PresentationSettings == Settings)
    {
        return true;
    }
    if (!Settings->IsValid())
    {
        return false;
    }
    HitReaction->Deactivate();
    ApplyBuffGlowVisual(0);
    MonsterPresentation->ResetCorpsePresentation();
    Gore->ResetPresentation();
    MonsterMesh->EmptyOverrideMaterials();
    MonsterMesh->SetSkeletalMesh(Settings->Gore->Body);
    MonsterMesh->SetPhysicsAsset(Settings->PhysicsAsset, true);
    MonsterMesh->SetRelativeTransform(Settings->MeshTransform);
    MonsterMesh->SetAnimInstanceClass(Settings->AnimationClass);
    HitReaction->ConfigurePresentation(Settings);
    if (auto *Gibs = GetWorld()->GetSubsystem<UBBBMonsterGibPresentationSubsystem>())
    {
        Gibs->Prepare(*Settings);
    }
    if (Settings->Blood)
    {
        if (auto *Blood = GetWorld()->GetSubsystem<UBBBMonsterBloodPresentationSubsystem>())
        {
            Blood->Prepare(*Settings->Blood);
        }
    }
    PresentationSettings = Settings;
    return true;
}

USkeletalMeshComponent* ABBBMonsterPresentationActor::GetMonsterMesh() const
{
    return MonsterMesh;
}

UBBBMonsterPresentationComponent* ABBBMonsterPresentationActor::GetMonsterPresentation() const
{
    return MonsterPresentation;
}

UBBBMonsterSoundPresentationComponent* ABBBMonsterPresentationActor::GetMonsterSoundPresentation() const
{
    return SoundPresentation;
}

UAudioComponent* ABBBMonsterPresentationActor::GetMonsterContactAudio() const
{
    return ContactAudio;
}

UBBBMonsterGorePresentationComponent* ABBBMonsterPresentationActor::GetMonsterGore() const
{
    return Gore;
}

void ABBBMonsterPresentationActor::SetActorHiddenInGame(const bool bNewHidden)
{
    Super::SetActorHiddenInGame(bNewHidden);
    // 模型被隐藏后声音不会自动停止 把这具身体正在播放的声音也清掉
    if (bNewHidden && SoundPresentation)
    {
        SoundPresentation->ResetPresentation();
    }
    if (bNewHidden && ContactAudio)
    {
        ContactAudio->Stop();
    }
    if (bNewHidden && MonsterPresentation)
    {
        MonsterPresentation->ResetCorpsePresentation();
    }
    if (bNewHidden && Gore)
    {
        Gore->ResetPresentation();
    }
    if (bNewHidden)
    {
        ApplyBuffGlowVisual(0, 0.0f, true);
    }
}

void ABBBMonsterPresentationActor::ApplyBuffGlowVisual(const uint8 GlowTier, const float DeltaTime, const bool bImmediate)
{
    static constexpr int32 BuffGlowCustomDataIndex = 10;
    static constexpr float FadeInRate = 2.2f;   // 约 0.45s 平滑淡入
    static constexpr float FadeOutRate = 1.55f; // 约 0.65s 平滑淡出

    const uint8 DesiredTier = (!IsHidden() && MonsterMesh) ? GlowTier : 0;
    if (!MonsterMesh)
    {
        ActiveBuffGlowTier = 0;
        BuffGlowAlpha = 0.0f;
        AppliedBuffGlowAlpha = -1.0f;
        return;
    }

    if (DesiredTier == 0)
    {
        if (ActiveBuffGlowTier == 0 && BuffGlowAlpha <= 0.0f)
        {
            return;
        }
        if (bImmediate || IsHidden() || DeltaTime <= 0.0f)
        {
            BuffGlowAlpha = 0.0f;
        }
        else
        {
            BuffGlowAlpha = FMath::Max(0.0f, BuffGlowAlpha - DeltaTime * FadeOutRate);
        }
        if (BuffGlowAlpha <= 0.0f)
        {
            if (ActiveBuffGlowTier != 0)
            {
                MonsterMesh->SetOverlayMaterial(nullptr);
                ActiveBuffGlowTier = 0;
            }
            if (AppliedBuffGlowAlpha != 0.0f)
            {
                MonsterMesh->SetCustomPrimitiveDataFloat(BuffGlowCustomDataIndex, 0.0f);
                AppliedBuffGlowAlpha = 0.0f;
            }
            return;
        }
        const float SmoothedAlpha = FMath::SmoothStep(0.0f, 1.0f, BuffGlowAlpha);
        if (!FMath::IsNearlyEqual(SmoothedAlpha, AppliedBuffGlowAlpha, 0.002f))
        {
            MonsterMesh->SetCustomPrimitiveDataFloat(BuffGlowCustomDataIndex, SmoothedAlpha);
            AppliedBuffGlowAlpha = SmoothedAlpha;
        }
        return;
    }

    if (bImmediate && ActiveBuffGlowTier != DesiredTier)
    {
        BuffGlowAlpha = 0.0f;
    }

    if (ActiveBuffGlowTier != DesiredTier)
    {
        static TWeakObjectPtr<UMaterialInterface> CachedAllyGlow;
        static TWeakObjectPtr<UMaterialInterface> CachedSelfGlow;
        auto ResolveGlowMaterial = [](TWeakObjectPtr<UMaterialInterface>& Cache, const TCHAR* AssetPath) -> UMaterialInterface*
        {
            UMaterialInterface* Mat = Cache.Get();
            if (!Mat)
            {
                Mat = LoadObject<UMaterialInterface>(nullptr, AssetPath);
                Cache = Mat;
            }
            return Mat;
        };
        UMaterialInterface* OverlayMat = DesiredTier >= 2
            ? ResolveGlowMaterial(CachedSelfGlow,
                TEXT("/Game/_Project/Mass/Monster/SpecialInfected/Shared/Aura/MI_TankBuffGlow_Self.MI_TankBuffGlow_Self"))
            : ResolveGlowMaterial(CachedAllyGlow,
                TEXT("/Game/_Project/Mass/Monster/SpecialInfected/Shared/Aura/MI_TankBuffGlow_Ally.MI_TankBuffGlow_Ally"));
        MonsterMesh->SetOverlayMaterial(OverlayMat);
        ActiveBuffGlowTier = DesiredTier;
    }

    BuffGlowAlpha = (DeltaTime > 0.0f)
        ? FMath::Min(1.0f, BuffGlowAlpha + DeltaTime * FadeInRate)
        : 1.0f;
    const float SmoothedAlpha = FMath::SmoothStep(0.0f, 1.0f, BuffGlowAlpha);
    if (!FMath::IsNearlyEqual(SmoothedAlpha, AppliedBuffGlowAlpha, 0.002f))
    {
        MonsterMesh->SetCustomPrimitiveDataFloat(BuffGlowCustomDataIndex, SmoothedAlpha);
        AppliedBuffGlowAlpha = SmoothedAlpha;
    }
}
