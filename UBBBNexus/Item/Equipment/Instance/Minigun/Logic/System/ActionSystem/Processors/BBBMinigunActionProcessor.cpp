#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/Processors/BBBMinigunActionProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ActionSystem/DomainData/Context/BBBMinigunActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/RuntimeData/BBBMinigunRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/BBBMinigunEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Config/BBBMinigunDefinition.h"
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

namespace
{
    void Clear(FBBBMinigunActionInputState &Input)
    {
        Input.bEquipRequested = false;
        Input.bBlockFireRequested = false;
        Input.bAllowFireRequested = false;
        Input.bPrimaryRequested = false;
        Input.bReloadRequested = false;
        Input.bLoadMagazineRequested = false;
        Input.bInterruptReloadRequested = false;
    }
}

void FBBBMinigunActionProcessor::Initialize(FBBBMinigunRuntimeData &Data, const UBBBMinigunDefinition &Definition)
{
    auto &State = Data.Action.ActionState;
    State.AmmoCapacity = FMath::Max(1, Definition.AmmoCapacity);
    State.LoadedAmmo = State.AmmoCapacity;
}

void FBBBMinigunActionProcessor::Stop(FBBBMinigunRuntimeData &Data)
{
    Data.Action.ActionState.bFireBlocked = false;
    Data.Action.ActionState.bIsReloading = false;
    Data.Action.ActionState.bReloadCompletedThisFrame = false;
    Data.Action.ActionState.bIsSpinning = false;
    Data.Action.ActionState.NextFireTimeSeconds = 0.0f;
    Data.Action.ActionState.SpinRevision = 0;
}

void FBBBMinigunActionProcessor::Update(FBBBMinigunActionUpdateContext &Context)
{
    auto &Input = Context.RuntimeData.Action.ActionInputState;
    auto &State = Context.RuntimeData.Action.ActionState;
    State.bEquippedThisFrame = Input.bEquipRequested;
    if (Context.bCausal && Input.bEquipRequested)
    {
        State.bHide = Context.Definition.bHideOnEquip;
    }
    if (Context.bCausal)
    {
        State.bReloadCompletedThisFrame = false;
    }

    // 镜像使用收到的动作状态 不再按本机玩家的输入推进同一动作
    if (!Context.bCausal)
    {
        if (State.FireSequence != Context.RuntimeData.Animation.ReadMinigunAnimationState().FireSequence
            && Context.RuntimeData.Animation.ReadMinigunAnimationState().bInitialized)
        {
            State.LastFireTimeSeconds = Context.World.GetTimeSeconds();
            SpawnProjectile(Context);
        }

        Clear(Input);
        return;
    }




    // 同帧收到区间结束与就绪通知时允许开火优先 不提前阻塞装备请求帧
    if (Input.bBlockFireRequested)
    {
        State.bFireBlocked = true;
    }
    if (Input.bAllowFireRequested)
    {
        State.bFireBlocked = false;
    }

    if (Input.bLoadMagazineRequested && State.bIsReloading)
    {
        State.LoadedAmmo = State.AmmoCapacity;
        State.bIsReloading = false;
        State.bReloadCompletedThisFrame = true;
        UE_LOG(LogTemp, Log, TEXT("[BBBMinigun] Reload completed Equipment=%s Sequence=%d"),
            *Context.Equipment.GetName(), State.ReloadSequence);
    }

    // 装入与生命周期结束同帧到达时保留装填成功事实 避免把正常完成误判为打断
    if (Input.bInterruptReloadRequested && !State.bReloadCompletedThisFrame)
    {
        Stop(Context.RuntimeData);
    }

    // 空弹开火请求通过既有输入槽提交换弹 由下一帧正常解析
    if (Input.bPrimaryRequested && State.LoadedAmmo == 0 && !State.bIsReloading
        && !State.bHide && !State.bFireBlocked && !State.bEquippedThisFrame && !Input.bReloadRequested)
    {
        Context.Equipment.SubmitInput(FBBBMinigunSecondaryLocalControlPacket{});
    }

    if (Input.bReloadRequested && !State.bIsReloading && State.LoadedAmmo < State.AmmoCapacity)
    {
        if (ensureMsgf(Context.Definition.CharacterReloadMontage && Context.Definition.EquipmentReloadMontage,
            TEXT("转管机枪换弹缺少角色或装备蒙太奇")))
        {
            State.bIsReloading = true;
            ++State.ReloadSequence;
        }
    }

    const bool bDriveMotor = Input.bPrimaryRequested && !State.bFireBlocked && !State.bIsReloading
        && State.LoadedAmmo > 0;
    // 进入旋转状态时只记一次开始后的时间点 持续更新不能每帧把它往后推
    if (bDriveMotor && !State.bIsSpinning)
    {
        State.NextFireTimeSeconds = Context.World.GetTimeSeconds() + FMath::Max(0.0f, Context.Definition.SpinUpSeconds);
        UE_LOG(LogTemp, Log, TEXT("[BBBMinigun] Motor started Equipment=%s SpinUp=%.3f"),
            *Context.Equipment.GetName(), Context.Definition.SpinUpSeconds);
    }
    if (!bDriveMotor && State.bIsSpinning)
    {
        UE_LOG(LogTemp, Log, TEXT("[BBBMinigun] Motor stopped Equipment=%s"), *Context.Equipment.GetName());
    }
    State.bIsSpinning = bDriveMotor;

    if (Input.bPrimaryRequested)
    {
        UE_LOG(LogTemp, VeryVerbose,
            TEXT("[BBBMinigun] PrimaryRequest Equipment=%s Reloading=%d Ammo=%d Elapsed=%.3f Required=%.3f"),
            *Context.Equipment.GetName(), State.bIsReloading, State.LoadedAmmo,
            Context.World.GetTimeSeconds() - State.LastFireTimeSeconds, Context.Definition.FireInterval);
    }

    if (State.bIsSpinning && Context.World.GetTimeSeconds() >= State.NextFireTimeSeconds)
    {
        if (ensureMsgf(Context.WeaponMesh.DoesSocketExist(Context.Definition.MuzzleSocketName),
            TEXT("转管机枪缺少枪口 Socket")))
        {
            const float CurrentTimeSeconds = Context.World.GetTimeSeconds();
            const float FireInterval = FMath::Max(0.01f, Context.Definition.FireInterval);
            for (int32 ShotIndex = 0; ShotIndex < 8 && State.LoadedAmmo > 0 && CurrentTimeSeconds >= State.NextFireTimeSeconds; ++ShotIndex)
            {
                const float ActualFireInterval = CurrentTimeSeconds - State.LastFireTimeSeconds;
                --State.LoadedAmmo;
                ++State.FireSequence;
                State.LastFireTimeSeconds = CurrentTimeSeconds;
                State.NextFireTimeSeconds += FireInterval;

                UE_LOG(LogTemp, VeryVerbose,
                    TEXT("[BBBMinigun] Shot Equipment=%s Definition=%s Sequence=%d ConfiguredInterval=%.3f ActualInterval=%.3f WorldTime=%.3f"),
                    *Context.Equipment.GetName(), *Context.Definition.GetPathName(), State.FireSequence,
                    Context.Definition.FireInterval, ActualFireInterval, CurrentTimeSeconds);

                // 本机先提交实体的出生输入 再通知装备做额外表现 镜像在前面已经返回
                const FTransform MuzzleTransform = Context.WeaponMesh.GetSocketTransform(Context.Definition.MuzzleSocketName);
                SpawnProjectile(Context);

                Context.Equipment.EmitShot(MuzzleTransform);
            }
            if (CurrentTimeSeconds >= State.NextFireTimeSeconds)
            {
                State.NextFireTimeSeconds = CurrentTimeSeconds + FireInterval;
            }
        }
    }

    Clear(Input);
}


void FBBBMinigunActionProcessor::SpawnProjectile(FBBBMinigunActionUpdateContext& Context)
{
    const UBBBProjectileDefinition* Definition = Context.Definition.ProjectileDefinition;
    UBBBMassSubsystem* Mass = Context.World.GetSubsystem<UBBBMassSubsystem>();
    if (!ensureMsgf(Mass != nullptr && Definition != nullptr && Definition->IsValid(),
        TEXT("转管机枪缺少有效 Mass 子弹配置 %s"), *Context.Equipment.GetName()))
    {
        return;
    }

    if (!ensureMsgf(Context.WeaponMesh.DoesSocketExist(Context.Definition.MuzzleSocketName),
        TEXT("转管机枪无法取得本机枪口")))
    {
        return;
    }

    FBBBProjectileSpawnLocalControlPacket Packet;
    Packet.LaunchTransform = Context.WeaponMesh.GetSocketTransform(Context.Definition.MuzzleSocketName);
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
    for (const FMassEntityHandle Entity : Entities)
    {
        Packet.LocalDirection = FMath::VRandCone(FVector::ForwardVector, FMath::DegreesToRadians(Definition->SpreadHalfAngleDegrees));
        ensureMsgf(Entity.IsSet() && Mass->SubmitInput(Entity, Packet),
            TEXT("转管机枪 Mass 子弹出生失败 %s"), *Context.Equipment.GetName());
    }
}
