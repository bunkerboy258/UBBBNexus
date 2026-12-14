#include "BBBMonsterSoundPresentationComponent.h"

#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSoundPresentationDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/HitReaction/BBBMonsterHitReactionFragment.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "Sound/SoundAttenuation.h"

UBBBMonsterSoundPresentationComponent::UBBBMonsterSoundPresentationComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    bAutoActivate = false;
    bAutoDestroy = false;
    bStopWhenOwnerDestroyed = true;
    bCanPlayMultipleInstances = false;
    bAllowSpatialization = true;
    bOverridePriority = true;
}

void UBBBMonsterSoundPresentationComponent::ResetPresentation()
{
    Stop();
    SetSound(nullptr);
    BoundInstance.Invalidate();
    BoundSettings = nullptr;
    VoiceIndex = INDEX_NONE;
    ObservedHitSerial = 0;
    ObservedActionId = 0;
    RequestedVoiceCount = 0;
    StartedVoiceCount = 0;
    LastVoiceEvent = NAME_None;
    ObservedState = EBBBMonsterBehavior::Idle;
    bDeathConsumed = false;
    bObservedCrawling = false;
    Priority = 1.0f;
    NextAmbientAt = 0.0f;
    NextHitAt = 0.0f;
    PreviousSound = nullptr;
    ContactTravel = 0.0f;
    ContactTime = -1.0f;
    bContactGrounded = true;
}

void UBBBMonsterSoundPresentationComponent::RequestVoice(const TArray<TObjectPtr<USoundBase>>& Pool, const FName Event, const bool bAction)
{
    if (!ensureMsgf(BoundSettings && Pool.Num() > 0, TEXT("[UBBBM][ZombieAudio]声音配置或声音池无效")))
    {
        return;
    }

    ++RequestedVoiceCount;
    LastVoiceEvent = Event;
    const bool bCombatVoice = Event == TEXT("Death") || Event == TEXT("Hit");
    const float AudibleDistance = bCombatVoice ? BoundSettings->GetCombatAudibleDistance() : BoundSettings->AudibleDistance;
    const float RequestedPriority = Event == TEXT("Death") ? 5.0f
        : Event == TEXT("Hit") ? 4.0f
        : Event == TEXT("Attack") ? 3.0f
        : Event == TEXT("Alert") ? 2.0f : 1.0f;
    // 同一个身体已经在播放优先级更高或相同的声音时 不用这次请求打断它
    if (IsPlaying() && Priority >= RequestedPriority)
    {
        return;
    }

    int32 Index = Random.RandRange(0, Pool.Num() - 1);
    // 有多条声音可选时尽量避开刚播放过的那条
    if (Pool.Num() > 1 && Pool[Index] == PreviousSound)
    {
        Index = (Index + 1) % Pool.Num();
    }

    if (GetWorld()->GetNetMode() == NM_DedicatedServer
        || !UGameplayStatics::AreAnyListenersWithinRange(this, GetComponentLocation(), AudibleDistance))
    {
        return;
    }

    Stop();
    SetSound(Pool[Index]);
    PreviousSound = Pool[Index];
    if (bCombatVoice)
    {
        AdjustAttenuation(BoundSettings->GetCombatAttenuationSettings());
    }
    else
    {
        SetOverrideAttenuation(false);
        SetAttenuationSettings(BoundSettings->Attenuation.Get());
    }
    ConcurrencySet.Reset();
    ConcurrencySet.Add(bAction ? BoundSettings->ActionConcurrency : BoundSettings->AmbientConcurrency);
    Priority = RequestedPriority;
    const auto* Listener = UGameplayStatics::GetPlayerCameraManager(this, 0);
    const float Distance = Listener ? FVector::Distance(Listener->GetCameraLocation(), GetComponentLocation()) : 0.0f;
    const float AmbientScale = bAction ? 1.0f : FMath::Lerp(0.65f, 0.2f, FMath::Clamp(Distance / BoundSettings->AudibleDistance, 0.0f, 1.0f));
    SetVolumeMultiplier(BoundSettings->Voices[VoiceIndex].Volume * AmbientScale);
    SetPitchMultiplier(EntityPitch);
    Play();
    if (IsPlaying())
    {
        ++StartedVoiceCount;
    }

    UE_LOG(LogTemp, Verbose, TEXT("[UBBBM][ZombieAudio]实例=%s 事件=%s 声线=%d 请求=%u 播放=%u"),
        *BoundInstance.ToString(), *Event.ToString(), VoiceIndex, RequestedVoiceCount, StartedVoiceCount);
}

void UBBBMonsterSoundPresentationComponent::ApplyContactFacts(UAudioComponent& Audio, const bool bGrounded,
    const bool bCrawling, const float Speed, const float Now, const bool bNewActor)
{
    if (bNewActor || ContactTime < 0.0f)
    {
        Audio.Stop();
        ContactTravel = Random.FRandRange(0.0f, 50.0f);
        ContactTime = Now;
        bContactGrounded = bGrounded;
        return;
    }
    const float Delta = FMath::Clamp(Now - ContactTime, 0.0f, 0.1f);
    ContactTime = Now;
    const bool bLanded = bGrounded && !bContactGrounded;
    bContactGrounded = bGrounded;
    if (!BoundSettings || bDeathConsumed || GetOwner()->IsHidden() || !bGrounded)
    {
        ContactTravel = 0.0f;
        Audio.Stop();
        return;
    }
    const float Stride = bCrawling ? 55.0f : Speed > 180.0f ? 130.0f : 70.0f;
    ContactTravel += Speed * Delta;
    const bool bStep = Speed > 20.0f && ContactTravel >= Stride;
    if (!bLanded && !bStep)
    {
        return;
    }
    ContactTravel = FMath::Fmod(ContactTravel, Stride);
    if (Audio.IsPlaying() || !UGameplayStatics::AreAnyListenersWithinRange(this, GetComponentLocation(), 1000.0f))
    {
        return;
    }
    const auto& Pool = bLanded ? BoundSettings->Landings : bCrawling ? BoundSettings->CrawlFriction : BoundSettings->Footsteps;
    if (!ensureMsgf(!Pool.IsEmpty(), TEXT("[BBBZombieAudio]地面接触素材未配置")))
    {
        return;
    }
    Audio.SetSound(Pool[Random.RandRange(0, Pool.Num() - 1)]);
    Audio.SetAttenuationSettings(BoundSettings->Attenuation);
    Audio.ConcurrencySet.Reset();
    Audio.ConcurrencySet.Add(BoundSettings->ContactConcurrency);
    Audio.SetVolumeMultiplier(bLanded ? 0.7f : bCrawling ? 0.3f : 0.4f);
    Audio.SetPitchMultiplier(EntityPitch * (bCrawling ? 0.7f : 0.9f));
    Audio.Play();
}

void UBBBMonsterSoundPresentationComponent::ApplyFacts(const FGuid& Instance, UBBBMonsterSoundPresentationDefinition* Settings,
    const EBBBMonsterBehavior State, const uint32 ActionId, const float ActionProgress,
    const FBBBMonsterHitReactionFragment& Hit, const bool bCrawling, const float Speed, const float Now, const bool bNewActor)
{
    if (!Settings || !GetOwner() || GetOwner()->IsHidden())
    {
        ResetPresentation();
        return;
    }

    if (!ensureMsgf(Instance.IsValid() && FMath::IsFinite(Now) && FMath::IsFinite(Speed)
        && FMath::IsFinite(ActionProgress) && FMath::IsFinite(Hit.Age), TEXT("[UBBBM][ZombieAudio]身份或声音表现时间无效")))
    {
        ResetPresentation();
        return;
    }

    if (bNewActor || Instance != BoundInstance || Settings != BoundSettings)
    {
        ResetPresentation();
        if (!ensureMsgf(Settings->IsValid(), TEXT("[UBBBM][ZombieAudio]声音配置不完整或包含循环素材")))
        {
            return;
        }

        BoundInstance = Instance;
        BoundSettings = Settings;
        Random.Initialize(static_cast<int32>(GetTypeHash(Instance)));
        VoiceIndex = static_cast<int32>(GetTypeHash(Instance) % Settings->Voices.Num());
        EntityPitch = Random.FRandRange(Settings->PitchMin, Settings->PitchMax);
        ObservedState = State;
        ObservedActionId = ActionId;
        ObservedHitSerial = Hit.Serial;
        bObservedCrawling = bCrawling;
        bDeathConsumed = State == EBBBMonsterBehavior::Dead;
        if (bDeathConsumed && ActionProgress >= 0.0f && ActionProgress < 1.0f
            && Hit.Serial != 0 && Hit.Age >= 0.0f && Hit.Age <= Settings->HitMaxAge)
        {
            RequestVoice(Settings->Voices[VoiceIndex].Death, TEXT("Death"), true);
        }
        const float InitialDelayMax = bCrawling ? Settings->CrawlIntervalMax
            : State == EBBBMonsterBehavior::Chase ? Settings->ChaseIntervalMax : Settings->IdleIntervalMax;
        NextAmbientAt = Now + Random.FRandRange(FMath::Min(0.5f, InitialDelayMax), InitialDelayMax);
        return;
    }

    const bool bNewAction = ActionId != ObservedActionId;
    const bool bNewHit = Hit.Serial != ObservedHitSerial;
    const bool bNewAlert = State == EBBBMonsterBehavior::Alert && ObservedState != EBBBMonsterBehavior::Alert;
    const bool bNewCrawl = bCrawling && !bObservedCrawling;
    const bool bNewChase = State == EBBBMonsterBehavior::Chase && ObservedState != EBBBMonsterBehavior::Chase;
    const FBBBMonsterSoundVoice& Voice = Settings->Voices[VoiceIndex];
    ObservedState = State;
    ObservedActionId = ActionId;
    ObservedHitSerial = Hit.Serial;
    bObservedCrawling = bCrawling;
    if (bNewChase && !bCrawling)
    {
        NextAmbientAt = FMath::Min(NextAmbientAt, Now + Random.FRandRange(0.2f, 0.8f));
    }

    if (State == EBBBMonsterBehavior::Dead)
    {
        if (!bDeathConsumed)
        {
            Stop();
            bDeathConsumed = true;
            RequestVoice(Voice.Death, TEXT("Death"), true);
        }

        return;
    }

    if (bDeathConsumed)
    {
        return;
    }

    if (bNewHit && Hit.Serial != 0 && Hit.Age >= 0.0f && Hit.Age <= Settings->HitMaxAge && Now >= NextHitAt)
    {
        NextHitAt = Now + Settings->HitInterval;
        NextAmbientAt = Now + Settings->CrawlIntervalMin;
        RequestVoice(Voice.Hit, TEXT("Hit"), true);
        return;
    }

    if (bNewAction && State == EBBBMonsterBehavior::Attack && ActionProgress >= 0.0f && ActionProgress <= 0.70f)
    {
        NextAmbientAt = Now + Settings->ChaseIntervalMin;
        RequestVoice(Voice.Attack, TEXT("Attack"), true);
        return;
    }

    if (bNewAlert)
    {
        NextAmbientAt = Now + Settings->ChaseIntervalMin;
        RequestVoice(Voice.Alert, TEXT("Alert"), true);
        return;
    }

    if (bNewCrawl)
    {
        NextAmbientAt = Now + Random.FRandRange(Settings->CrawlIntervalMin, Settings->CrawlIntervalMax);
        RequestVoice(Voice.Crawl, TEXT("Crawl"), false);
        return;
    }

    if (State == EBBBMonsterBehavior::Attack || State == EBBBMonsterBehavior::Alert || Now < NextAmbientAt || IsPlaying())
    {
        return;
    }

    if (bCrawling)
    {
        NextAmbientAt = Now + Random.FRandRange(Settings->CrawlIntervalMin, Settings->CrawlIntervalMax);
        RequestVoice(Voice.Crawl, TEXT("Crawl"), false);
        return;
    }

    if (State == EBBBMonsterBehavior::Chase)
    {
        const float Cadence = FMath::Clamp(300.0f / FMath::Max(Speed, 100.0f), 0.7f, 1.5f);
        NextAmbientAt = Now + Random.FRandRange(Settings->ChaseIntervalMin, Settings->ChaseIntervalMax) * Cadence;
        RequestVoice(Voice.Chase, TEXT("Chase"), false);
        return;
    }

    NextAmbientAt = Now + Random.FRandRange(Settings->IdleIntervalMin, Settings->IdleIntervalMax);
    RequestVoice(Voice.Idle, TEXT("Idle"), false);
}
