#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ActionSystem/Processors/BBBMeleeContactProcessor.h"
#include "BBBWork/UBBBNexus/Combat/BBBHitReceiver.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/BBBMeleeEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Config/BBBMeleeDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ActionSystem/DomainData/Context/BBBMeleeActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Input/LocalControl/Health/FBBBMonsterDamageLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterBodyPartDefinition.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"

void FBBBMeleeContactProcessor::Update(FBBBMeleeActionUpdateContext &Context)
{
    auto &State = Context.RuntimeData.Action.ActionState;
    // 动画窗口关闭或动作已经结束时 不继续使用上一帧的姿势
    if (!State.bContactOpen || !State.bAttacking || !Context.bCausal)
    {
        return;
    }
    const FVector Base = Context.WeaponMesh.GetSocketLocation(Context.Definition.TraceStartSocket);
    const FVector Tip = Context.WeaponMesh.GetSocketLocation(Context.Definition.TraceEndSocket);
    const FVector PreviousBase = State.bHasPreviousPose ? State.PreviousBase : Base;
    const FVector PreviousTip = State.bHasPreviousPose ? State.PreviousTip : Tip;
    State.PreviousBase = Base;
    State.PreviousTip = Tip;
    State.bHasPreviousPose = true;
    auto *Mass = Context.World.GetSubsystem<UBBBMassSubsystem>();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBMelee), false);
    Params.AddIgnoredActor(&Context.Character);
    Params.AddIgnoredActor(&Context.Equipment);
    const float Length = FVector::Distance(Base, Tip);
    const int32 Samples = FMath::Clamp(FMath::CeilToInt(Length / (Context.Definition.TraceRadius * 1.5f)), 2, 32);
    for (int32 Index = -1; Index <= Samples; ++Index)
    {
        const float Fraction = float(FMath::Max(Index, 0)) / Samples;
        const FVector Start = Index < 0 ? Base : FMath::Lerp(PreviousBase, PreviousTip, Fraction);
        const FVector End = Index < 0 ? Tip : FMath::Lerp(Base, Tip, Fraction);
        FHitResult Hit;
        bool bWorldHit = Context.World.SweepSingleByChannel(Hit, Start, End, FQuat::Identity,
            Context.Definition.CollisionChannel, FCollisionShape::MakeSphere(Context.Definition.TraceRadius), Params);
        FHitResult PawnHit;
        if (Context.World.SweepSingleByObjectType(PawnHit, Start, End, FQuat::Identity,
            FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Context.Definition.TraceRadius), Params)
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
        const bool bEntityHit = Mass && Mass->TraceEntities(Start, End, Context.Definition.TraceRadius,
            State.HitEntities, Entity, HitTime, Position, Normal, Surface, Part);
        const FVector Direction = (End - Start).GetSafeNormal(SMALL_NUMBER, Context.Character.GetActorForwardVector());
        FBBBHitContribution Value{Context.Definition.Damage, NAME_None, Position, Direction};
        Value.AddDurableDamage = Context.Definition.DurableDamage;
        Value.AddStagger = Context.Definition.StaggerValue;
        Value.AddVelocity = Context.Character.GetActorForwardVector().GetSafeNormal2D() * Context.Definition.ImpactSpeed;
        Value.AddHoldSeconds = Context.Definition.ImpactHoldSeconds;
        Value.AttackId = State.AttackId;
        Value.AttackTime = State.AttackTime;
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
                State.HitEntities.Add(Entity);
                ++State.HitCount;
                UE_LOG(LogTemp, Log, TEXT("[BBBMelee] Mass hit Attack=%d Entity=%d Damage=%.1f"),
                    State.AttackSequence, Entity.Index, Context.Definition.Damage);
            }
            continue;
        }
        AActor *Actor = bWorldHit ? Hit.GetActor() : nullptr;
        if (IsValid(Actor) && Actor->CanBeDamaged() && !State.HitActors.Contains(Actor))
        {
            State.HitActors.Add(Actor);
            Value.Bone = Hit.BoneName;
            Value.Position = Hit.ImpactPoint;
            Value.Normal = Hit.ImpactNormal;
            BBBHitReceiver::Submit(Actor, Value);
            ++State.HitCount;
            UE_LOG(LogTemp, Log, TEXT("[BBBMelee] Actor hit Attack=%d Target=%s Damage=%.1f"),
                State.AttackSequence, *Actor->GetName(), Context.Definition.Damage);
        }
    }
}
