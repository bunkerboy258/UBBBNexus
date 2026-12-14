#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterQuickMeleeContactProcessor.h"
#include "BBBWork/UBBBNexus/Combat/BBBHitReceiver.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/Context/BBBCharacterInteractionUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Input/LocalControl/Health/FBBBMonsterDamageLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterBodyPartDefinition.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"

void FBBBCharacterQuickMeleeContactProcessor::Update(FBBBCharacterInteractionUpdateContext &Context) const
{
    auto &State = Context.RuntimeData.Interaction.InteractionUseState;
    auto &Inputs = Context.RuntimeData.Interaction.InteractionInputState;
    // 同一个动画可能连续播放 两次通知要按使用序号区分
    if (Inputs.MeleeBeginTokens.Contains(State.UseSerial))
    {
        State.bMeleeContact = true;
        State.bHasMeleePose = false;
    }
    if (Inputs.MeleeEndTokens.Contains(State.UseSerial))
    {
        State.bMeleeContact = false;
    }
    Inputs.MeleeBeginTokens.Reset();
    Inputs.MeleeEndTokens.Reset();
    if (Context.bIsMirror || !State.bBusy || !State.Fact.bQuickMelee || !State.bMeleeContact ||
        !Context.Character.IsItemUsable() || !Context.Character.GetWorld())
    {
        return;
    }
    auto &World = *Context.Character.GetWorld();
    const auto &Config = Context.Character.GetCharacterConfig();
    const FVector Base = Context.CharacterMesh.GetSocketLocation(TEXT("hand_r"));
    const FVector Tip = Base + Context.Character.GetActorForwardVector() * Config.QuickMeleeReach;
    const FVector PreviousBase = State.bHasMeleePose ? State.PreviousMeleeBase : Base;
    const FVector PreviousTip = State.bHasMeleePose ? State.PreviousMeleeTip : Tip;
    State.PreviousMeleeBase = Base;
    State.PreviousMeleeTip = Tip;
    State.bHasMeleePose = true;
    auto *Mass = World.GetSubsystem<UBBBMassSubsystem>();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBMelee), false);
    Params.AddIgnoredActor(&Context.Character);
    Params.AddIgnoredActor(Context.Character.GetHeldItem());
    const float Length = FVector::Distance(Base, Tip);
    const int32 Samples = FMath::Clamp(FMath::CeilToInt(Length / (Config.QuickMeleeRadius * 1.5f)), 2, 32);
    for (int32 Index = -1; Index <= Samples; ++Index)
    {
        const float Fraction = float(FMath::Max(Index, 0)) / Samples;
        const FVector Start = Index < 0 ? Base : FMath::Lerp(PreviousBase, PreviousTip, Fraction);
        const FVector End = Index < 0 ? Tip : FMath::Lerp(Base, Tip, Fraction);
        FHitResult Hit;
        bool bWorldHit = World.SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Visibility,
                                                          FCollisionShape::MakeSphere(Config.QuickMeleeRadius), Params);
        FHitResult PawnHit;
        if (World.SweepSingleByObjectType(PawnHit, Start, End, FQuat::Identity,
                                          FCollisionObjectQueryParams(ECC_Pawn),
                                          FCollisionShape::MakeSphere(Config.QuickMeleeRadius), Params)
            && (!bWorldHit || PawnHit.Time < Hit.Time))
        {
            Hit = PawnHit;
            bWorldHit = true;
        }
        FMassEntityHandle Entity;
        float HitTime = 1.0f;
        FVector Position = FVector::ZeroVector;
        FVector Normal = FVector::ZeroVector;
        EPhysicalSurface Surface = SurfaceType_Default;
        uint8 Part = 0;
        const bool bEntityHit = Mass && Mass->TraceEntities(Start, End, Config.QuickMeleeRadius, State.MeleeEntities,
                                                            Entity, HitTime, Position, Normal, Surface, Part);
        const FVector Direction = (End - Start).GetSafeNormal(SMALL_NUMBER, Context.Character.GetActorForwardVector());
        FBBBHitContribution Value{Config.QuickMeleeDamage, NAME_None, Position, Direction};
        Value.AddDurableDamage = Config.QuickMeleeDurableDamage;
        Value.AddStagger = Config.QuickMeleeStaggerValue;
        Value.AddVelocity = Context.Character.GetActorForwardVector().GetSafeNormal2D() * Config.QuickMeleeImpactSpeed;
        Value.AddHoldSeconds = Config.QuickMeleeImpactHoldSeconds;
        Value.AttackId = State.MeleeAttackId;
        Value.AttackTime = State.MeleeAttackTime;
        Value.SourcePosition = Context.Character.GetActorLocation();
        Value.bHasSourcePosition = true;
        const auto* SourcePlayer = Context.Character.GetPlayerState();
        Value.PlayerId = SourcePlayer ? SourcePlayer->GetPlayerId() : INDEX_NONE;
        if (bEntityHit && (!bWorldHit || HitTime < Hit.Time))
        {
            auto *Player = Context.Character.GetPlayerState();
            if (!ensureMsgf(Player && Player->GetPlayerId() >= 0, TEXT("近战伤害缺少稳定玩家身份")))
            {
                continue;
            }
            Value.Part = Part;
            Value.Normal = Normal;
            Value.PlayerId = Player->GetPlayerId();
            FBBBMonsterDamageLocalControlPacket Packet{{Value}};
            if (Mass->SubmitInput(Entity, MoveTemp(Packet)))
            {
                State.MeleeEntities.Add(Entity);
                UE_LOG(LogTemp, Log, TEXT("[BBBMelee] Mass hit Attack=%d Entity=%d Damage=%.1f"), State.UseSerial,
                       Entity.Index, Config.QuickMeleeDamage);
            }
            continue;
        }
        AActor *Actor = bWorldHit ? Hit.GetActor() : nullptr;
        if (IsValid(Actor) && Actor->CanBeDamaged() && !State.MeleeActors.Contains(Actor))
        {
            State.MeleeActors.Add(Actor);
            Value.Bone = Hit.BoneName;
            Value.Position = Hit.ImpactPoint;
            Value.Normal = Hit.ImpactNormal;
            BBBHitReceiver::Submit(Actor, Value);
            UE_LOG(LogTemp, Log, TEXT("[BBBMelee] Actor hit Attack=%d Target=%s Damage=%.1f"), State.UseSerial,
                   *Actor->GetName(), Config.QuickMeleeDamage);
        }
    }
}
