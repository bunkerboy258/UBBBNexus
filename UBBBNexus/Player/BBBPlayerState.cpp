#include "BBBWork/UBBBNexus/Player/BBBPlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"


ABBBPlayerState::ABBBPlayerState()
{
    SetNetUpdateFrequency(100.0f);
    SetMinNetUpdateFrequency(30.0f);

    static ConstructorHelpers::FObjectFinder<USoundWave> Confirmation(
        TEXT("/Game/_ThirdParty/Audio/SFXMint/SFXMint_Elimination_Hitmarker_04.SFXMint_Elimination_Hitmarker_04"));
    KillConfirmationSound = Confirmation.Object;
}

void ABBBPlayerState::BeginPlay()
{
    Super::BeginPlay();
}

void ABBBPlayerState::PostNetInit()
{
    Super::PostNetInit();
    bKillCountsInitialized = true;
}

void ABBBPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    // 击杀数只发给玩家本人 其他人仍需要阵营和头像信息
    DOREPLIFETIME_CONDITION(ABBBPlayerState, KillCounts, COND_OwnerOnly);
    DOREPLIFETIME(ABBBPlayerState, FactionName);
    DOREPLIFETIME(ABBBPlayerState, AccountId);
    DOREPLIFETIME(ABBBPlayerState, AvatarHash);
}

void ABBBPlayerState::CopyProperties(APlayerState* PlayerState)
{
    Super::CopyProperties(PlayerState);
    if (auto* Target = Cast<ABBBPlayerState>(PlayerState))
    {
        Target->FactionName = FactionName;
        Target->AccountId = AccountId;
        Target->AvatarHash = AvatarHash;
    }
}

void ABBBPlayerState::SetFactionName(const FName InFactionName)
{
    if (!HasAuthority() || InFactionName.IsNone())
    {
        return;
    }
    FactionName = InFactionName;
    ForceNetUpdate();
}

void ABBBPlayerState::SetAvatarIdentity(const int64 InAccountId, const FString& InAvatarHash)
{
    if (!HasAuthority())
    {
        return;
    }
    AccountId = InAccountId;
    AvatarHash = InAvatarHash;
    ForceNetUpdate();
}

void ABBBPlayerState::AddConfirmedKills(const FBBBPlayerKillCounts& ConfirmedKills)
{
    if (!HasAuthority() || (ConfirmedKills.CommonKills <= 0 && ConfirmedKills.SpecialKills <= 0))
    {
        return;
    }

    KillCounts.CommonKills += ConfirmedKills.CommonKills;
    KillCounts.SpecialKills += ConfirmedKills.SpecialKills;
    ForceNetUpdate();
    PlayKillConfirmation();
}

void ABBBPlayerState::OnRep_KillCounts(const FBBBPlayerKillCounts& Previous)
{
    // 首次收到的总数包含之前的击杀 只在后续计数增加时播放提示音
    if (bKillCountsInitialized &&
        (KillCounts.CommonKills > Previous.CommonKills || KillCounts.SpecialKills > Previous.SpecialKills))
    {
        PlayKillConfirmation();
    }
}

void ABBBPlayerState::PlayKillConfirmation() const
{
    const APlayerController* Controller = GetPlayerController();
    if (KillConfirmationSound && Controller && Controller->IsLocalPlayerController())
    {
        UGameplayStatics::PlaySound2D(this, KillConfirmationSound);
    }
}
