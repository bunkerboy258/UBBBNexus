#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleActionProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentSecondaryLocalControlPacket.h"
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

namespace
{
    void Clear(FBBBRifleActionInputState &Input)
    {
        Input.bEquipRequested = false;
        Input.bBlockFireRequested = false;
        Input.bAllowFireRequested = false;
        Input.bPrimaryRequested = false;
        Input.PrimaryPressCount = 0;
        Input.bReloadRequested = false;
        Input.bLoadMagazineRequested = false;
        Input.bInterruptReloadRequested = false;
    }
}

void FBBBRifleActionProcessor::Initialize(FBBBRifleRuntimeData &Data, const UBBBRifleDefinition &Definition)
{
    auto &State = Data.Action.ActionState;
    State.AmmoCapacity = FMath::Max(1, Definition.AmmoCapacity);
    State.LoadedAmmo = State.AmmoCapacity;
}

void FBBBRifleActionProcessor::Stop(FBBBRifleRuntimeData &Data)
{
    Data.Action.ActionState.bFireBlocked = false;
    Data.Action.ActionState.bIsReloading = false;
    Data.Action.ActionState.bReloadCompletedThisFrame = false;
    Data.Action.ActionState.NextFireTimeSeconds = 0.0f;
    Data.Action.ActionState.PendingPrimaryUntilSeconds = -1.0f;
}

void FBBBRifleActionProcessor::Update(FBBBRifleActionUpdateContext &Context)
{
    auto &Input = Context.RuntimeData.Action.ActionInputState;
    auto &State = Context.RuntimeData.Action.ActionState;
    // 先发布控制端和镜像共用的本帧标记. 镜像的动作结果已由输入解析写入.
    State.bEquippedThisFrame = Input.bEquipRequested;
    if (Context.bCausal && Input.bEquipRequested)
    {
        State.bHide = Context.Definition.bHideOnEquip;
    }
    if (Context.bCausal)
    {
        State.bReloadCompletedThisFrame = false;
    }

    // 镜像读的是已经收到的动作序号 这里处理完就返回 不再检查本机按键
    if (!Context.bCausal)
    {
        if (State.FireSequence != Context.RuntimeData.Animation.ReadRifleAnimationState().FireSequence
            && Context.RuntimeData.Animation.ReadRifleAnimationState().bInitialized)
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
        UE_LOG(LogTemp, Log, TEXT("[BBBRifle] Reload completed Equipment=%s Sequence=%d"),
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
        Context.Equipment.SubmitInput(FBBBEquipmentSecondaryLocalControlPacket<>{});
    }

    // 这里登记新动作的开始. 动画和网络在各自更新阶段读取同一序号.
    if (Input.bReloadRequested && !State.bIsReloading && State.LoadedAmmo < State.AmmoCapacity)
    {
        if (ensureMsgf(Context.Definition.CharacterReloadMontage && Context.Definition.EquipmentReloadMontage,
            TEXT("步枪换弹缺少角色或装备蒙太奇")))
        {
            State.bIsReloading = true;
            ++State.ReloadSequence;
        }
    }

    if (Input.bPrimaryRequested)
    {
        UE_LOG(LogTemp, VeryVerbose,
            TEXT("[BBBRifle] PrimaryRequest Equipment=%s Reloading=%d Ammo=%d Elapsed=%.3f Required=%.3f"),
            *Context.Equipment.GetName(), State.bIsReloading, State.LoadedAmmo,
            Context.World.GetTimeSeconds() - State.LastFireTimeSeconds, Context.Definition.FireInterval);
    }

    const float CurrentTimeSeconds = Context.World.GetTimeSeconds();
    const float FireInterval = FMath::Max(0.01f, Context.Definition.FireInterval);
    const bool bReady = !State.bHide && !State.bFireBlocked && !State.bIsReloading
        && !State.bEquippedThisFrame && State.LoadedAmmo > 0;

    if (Context.Definition.bAutomaticFire)
    {
        State.PendingPrimaryUntilSeconds = -1.0f;
        const bool bCanFire = Input.bPrimaryRequested && !State.bFireBlocked && !State.bIsReloading && State.LoadedAmmo > 0;
        if (!bCanFire)
        {
            State.NextFireTimeSeconds = 0.0f;
        }

        if (bCanFire && State.NextFireTimeSeconds <= 0.0f)
        {
            State.NextFireTimeSeconds = FMath::Max(CurrentTimeSeconds, State.LastFireTimeSeconds + FireInterval);
        }

        if (bCanFire && CurrentTimeSeconds >= State.NextFireTimeSeconds)
        {
            if (ensureMsgf(Context.WeaponMesh.DoesSocketExist(Context.Definition.MuzzleSocketName),
                TEXT("步枪缺少枪口 Socket")))
            {
                for (int32 ShotIndex = 0; ShotIndex < 8 && State.LoadedAmmo > 0 && CurrentTimeSeconds >= State.NextFireTimeSeconds; ++ShotIndex)
                {
                    const float ActualFireInterval = CurrentTimeSeconds - State.LastFireTimeSeconds;
                    --State.LoadedAmmo;
                    ++State.FireSequence;
                    State.LastFireTimeSeconds = CurrentTimeSeconds;
                    State.NextFireTimeSeconds += FireInterval;

                    UE_LOG(LogTemp, VeryVerbose,
                        TEXT("[BBBRifle] Shot Equipment=%s Definition=%s Sequence=%d ConfiguredInterval=%.3f ActualInterval=%.3f WorldTime=%.3f"),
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
    }
    else
    {
        State.NextFireTimeSeconds = 0.0f;
        // 按住期间也会收到输入 另看 PressCount 才知道本轮有没有新按下
        const bool bPrimaryPressed = Input.PrimaryPressCount > 0;
        if (!bReady || !Input.bPrimaryRequested)
        {
            State.PendingPrimaryUntilSeconds = -1.0f;
        }
        if (bReady && bPrimaryPressed)
        {
            State.PendingPrimaryUntilSeconds = CurrentTimeSeconds + FMath::Min(0.08f, FireInterval);
        }
        if (bReady && State.PendingPrimaryUntilSeconds >= CurrentTimeSeconds
            && CurrentTimeSeconds - State.LastFireTimeSeconds >= FireInterval)
        {
            if (ensureMsgf(Context.WeaponMesh.DoesSocketExist(Context.Definition.MuzzleSocketName),
                TEXT("步枪缺少枪口 Socket")))
            {
                const float ActualFireInterval = CurrentTimeSeconds - State.LastFireTimeSeconds;
                --State.LoadedAmmo;
                ++State.FireSequence;
                State.PendingPrimaryUntilSeconds = -1.0f;
                State.LastFireTimeSeconds = CurrentTimeSeconds;

                UE_LOG(LogTemp, VeryVerbose,
                    TEXT("[BBBRifle] Shot Equipment=%s Definition=%s Sequence=%d ConfiguredInterval=%.3f ActualInterval=%.3f WorldTime=%.3f"),
                    *Context.Equipment.GetName(), *Context.Definition.GetPathName(), State.FireSequence,
                    Context.Definition.FireInterval, ActualFireInterval, CurrentTimeSeconds);

                // 本机先提交实体的出生输入 再通知装备做额外表现 镜像在前面已经返回
                const FTransform MuzzleTransform = Context.WeaponMesh.GetSocketTransform(Context.Definition.MuzzleSocketName);
                SpawnProjectile(Context);

                Context.Equipment.EmitShot(MuzzleTransform);
            }
        }
    }

    Clear(Input);
}

//// 与 Mass 的交接边界. 共享定义提供配置 本次运行数据随实体输入提交.

void FBBBRifleActionProcessor::SpawnProjectile(FBBBRifleActionUpdateContext& Context)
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
            TEXT("步枪 Mass 子弹出生失败 %s"), *Context.Equipment.GetName());
    }
}
