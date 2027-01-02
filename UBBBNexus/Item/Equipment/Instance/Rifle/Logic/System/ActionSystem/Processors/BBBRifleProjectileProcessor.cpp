#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleProjectileProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/Context/BBBRifleActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Config/BBBProjectileDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Input/LocalControl/Spawn/FBBBProjectileSpawnLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassSubsystem.h"
#include "MassEntityConfigAsset.h"
#include "StructUtils/StructView.h"
#include "NiagaraDataChannelAsset.h"
#include "NiagaraSystem.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

void FBBBRifleProjectileProcessor::SpawnProjectile(FBBBRifleActionUpdateContext &Context)
{
    const UBBBProjectileDefinition* Definition = Context.Definition.ProjectileDefinition;
    UBBBMassSubsystem* Mass = Context.World.GetSubsystem<UBBBMassSubsystem>();
    if (!ensureMsgf(Mass != nullptr && Definition != nullptr && Definition->IsValid(),
        TEXT("步枪缺少有效 Mass 子弹配置 %s"), *Context.Equipment.GetName()))
    {
        return;
    }

    if (!ensureMsgf(Context.WeaponMesh.DoesSocketExist(Context.Definition.MuzzleSocketName),
        TEXT("步枪无法取得本机枪口")))
    {
        return;
    }

    FBBBProjectileSpawnLocalControlPacket Packet;
    Packet.LaunchTransform = Context.WeaponMesh.GetSocketTransform(Context.Definition.MuzzleSocketName);
    // 沿膛线从持枪者所在平面检查到枪口 在第一处遮挡前交给正常弹道碰撞
    const FVector Muzzle = Packet.LaunchTransform.GetLocation();
    const FVector Axis = Packet.LaunchTransform.GetRotation().GetForwardVector();
    const double Reach = FVector::DotProduct(Muzzle - Context.Character.GetActorLocation(), Axis);
    if (Reach > 0.0)
    {
        FCollisionQueryParams Query(SCENE_QUERY_STAT(BBBRifleBore), false, &Context.Character);
        Query.AddIgnoredActor(&Context.Equipment);
        FHitResult Block;
        if (Context.World.SweepSingleByChannel(Block, Muzzle - Axis * Reach, Muzzle, FQuat::Identity,
            Definition->CollisionChannel, FCollisionShape::MakeSphere(Definition->CollisionRadiusCm), Query))
        {
            if (Block.bStartPenetrating)
            {
                return;
            }
            Packet.LaunchTransform.SetLocation(Block.Location - Axis * FMath::Min(0.5, double(Block.Distance)));
        }
    }
    Packet.Speed = Definition->InitialSpeedCmPerSecond;
    Packet.GravityScale = Definition->GravityScale;
    Packet.ExplosionRadiusCm = Definition->ExplosionRadiusCm;
    Packet.bDamageInstigator = Definition->bDamageInstigator;
    Packet.FuseSeconds = Definition->FuseSeconds;
    Packet.bDetonateOnImpact = Definition->bDetonateOnImpact;
    Packet.bBounceOnImpact = Definition->bBounceOnImpact;
    Packet.BounceRestitution = Definition->BounceRestitution;
    Packet.Mesh = Definition->Mesh.Get();
    Packet.MeshRelativeTransform = Definition->MeshRelativeTransform;
    Packet.Lifetime = Definition->MaximumLifetimeSeconds;
    Packet.Damage = Definition->BaseDamage;
    Packet.DurableDamage = Definition->DurableDamage;
    Packet.StaggerValue = Definition->StaggerValue;
    Packet.WoundStrength = Definition->WoundStrength;
    Packet.Radius = Definition->CollisionRadiusCm;
    Packet.Penetrations = Definition->MaximumPenetrations;
    Packet.PenetrationMultiplier = Definition->PenetrationDamageMultiplier;
    Packet.CollisionChannel = Definition->CollisionChannel;
    Packet.Source = &Context.Equipment;
    Packet.Pawn = &Context.Character;
    Packet.Controller = Context.Character.GetController();
    Packet.Channel = Definition->PresentationChannel.Get();
    Packet.System = Definition->PresentationSystem.Get();
    Packet.ImpactChannel = Definition->ImpactChannel.Get();
    Packet.TracerLengthCm = Definition->TracerLengthCm;
    Packet.TracerWidthCm = Definition->TracerWidthCm;
    Packet.TracerColor = Definition->TracerColor;
    // 镜像也要创建实体来显示轨迹 所以在出生包里单独标明谁可以提交伤害
    Packet.bCanCauseDamage = Context.bCausal;

    TArray<FMassEntityHandle> Entities;
    // 这里直接取一批实体 逐个交给 SubmitInput 不经过世界帧尾的批次队列
    if (!Mass->AcquireProjectiles(*Definition->EntityConfig, Definition->ProjectilesPerShot, Entities))
    {
        return;
    }
    const auto &Action = Context.RuntimeData.Action.ReadRifleActionState();
    const float Spread = Definition->SpreadHalfAngleDegrees
        * (Action.bAimedShot ? 1.0f : FMath::Max(1.0f, Context.Definition.HipSpreadScale));
    for (const FMassEntityHandle Entity : Entities)
    {
        Packet.LocalDirection = FMath::VRandCone(FVector::ForwardVector, FMath::DegreesToRadians(Spread));
        ensureMsgf(Entity.IsSet() && Mass->SubmitInput(Entity, Packet),
            TEXT("步枪 Mass 子弹出生失败 %s"), *Context.Equipment.GetName());
    }
}
