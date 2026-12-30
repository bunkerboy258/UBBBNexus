#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRiflePrimaryActionProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/Context/BBBRifleActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleProjectileProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/Processors/BBBRiflePresentationProcessor.h"

void FBBBRiflePrimaryActionProcessor::UpdatePermission(FBBBRifleActionUpdateContext &Context)
{
    const auto &Input = Context.RuntimeData.Action.ReadRifleActionInputState();
    auto &State = Context.RuntimeData.Action.ActionState;
    // 同帧收到区间结束与就绪通知时允许开火优先 不提前阻塞装备请求帧
    if (Input.bBlockFireRequested)
    {
        State.bFireBlocked = true;
    }
    if (Input.bAllowFireRequested)
    {
        State.bFireBlocked = false;
    }

}

void FBBBRiflePrimaryActionProcessor::Update(FBBBRifleActionUpdateContext &Context)
{
    const auto &Input = Context.RuntimeData.Action.ReadRifleActionInputState();
    auto &State = Context.RuntimeData.Action.ActionState;
    if (Input.bPrimaryRequested)
    {
        UE_LOG(LogTemp, VeryVerbose,
            TEXT("[BBBRifle] PrimaryRequest Equipment=%s Reloading=%d Ammo=%d Elapsed=%.3f Required=%.3f"),
            *Context.Equipment.GetName(), State.bIsReloading, State.LoadedAmmo,
            Context.World.GetTimeSeconds() - State.LastFireTimeSeconds, Context.Definition.FireInterval);
    }

    const float CurrentTimeSeconds = Context.World.GetTimeSeconds();
    const float FireInterval = FMath::Max(0.01f, Context.Definition.FireInterval);
    const bool bReady = Context.Equipment.IsEquipped() && Context.Character.IsItemUsable()
        && !Context.Character.GetHandAction().IsActive() && !State.bHide && !State.bFireBlocked && !State.bIsReloading
        && !State.bEquippedThisFrame && State.LoadedAmmo > 0;

    // 抬枪期间保留一次短按 切枪 换弹或失去许可时立即取消 镜像只回放确认的射击
    if (!bReady)
    {
        State.PendingPrimaryUntilSeconds = -1.0f;
    }
    else if (Input.PrimaryPressCount > 0)
    {
        State.PendingPrimaryUntilSeconds = CurrentTimeSeconds + Context.Definition.RaisePressWindow;
    }
    const bool bRequested = State.PendingPrimaryUntilSeconds >= CurrentTimeSeconds
        || (Context.Definition.bAutomaticFire && Input.bPrimaryRequested);
    bool bCanFire = false;
    if (bReady && bRequested && Context.WeaponMesh.DoesSocketExist(Context.Definition.MuzzleSocketName))
    {
        const FTransform Barrel = Context.WeaponMesh.GetSocketTransform(Context.Definition.MuzzleSocketName);
        const FVector ToTarget = Context.Character.GetPoseAimTargetWorld() - Barrel.GetLocation();
        // 弹道从真实枪口发出 禁止枪身仍朝下时生成第一发
        constexpr double MaxErrorDegrees = 2.0;
        bCanFire = FVector::DotProduct(Barrel.GetUnitAxis(EAxis::X), ToTarget.GetSafeNormal())
            >= FMath::Cos(FMath::DegreesToRadians(MaxErrorDegrees));
    }
    if (Context.Definition.bAutomaticFire)
    {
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
                    State.PendingPrimaryUntilSeconds = -1.0f;
                    --State.LoadedAmmo;
                    ++State.FireSequence;
                    State.bAimedShot = Context.Character.IsAimingWeapon();
                    State.ShotTime = Context.Character.GetActionTime();
                    State.LastFireTimeSeconds = CurrentTimeSeconds;
                    State.NextFireTimeSeconds += FireInterval;

                    UE_LOG(LogTemp, VeryVerbose,
                        TEXT("[BBBRifle] Shot Equipment=%s Definition=%s Sequence=%d ConfiguredInterval=%.3f ActualInterval=%.3f WorldTime=%.3f"),
                        *Context.Equipment.GetName(), *Context.Definition.GetPathName(), State.FireSequence,
                        Context.Definition.FireInterval, ActualFireInterval, CurrentTimeSeconds);

                    // 本机先提交实体的出生输入 再通知装备做额外表现 镜像由独立处理器处理
                    const FTransform MuzzleTransform = Context.WeaponMesh.GetSocketTransform(Context.Definition.MuzzleSocketName);
                    FBBBRifleProjectileProcessor::SpawnProjectile(Context);

                    FBBBRiflePresentationProcessor::EmitShot(Context.Equipment, MuzzleTransform);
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
        if (bCanFire
            && CurrentTimeSeconds - State.LastFireTimeSeconds >= FireInterval)
        {
            if (ensureMsgf(Context.WeaponMesh.DoesSocketExist(Context.Definition.MuzzleSocketName),
                TEXT("步枪缺少枪口 Socket")))
            {
                const float ActualFireInterval = CurrentTimeSeconds - State.LastFireTimeSeconds;
                --State.LoadedAmmo;
                ++State.FireSequence;
                State.bAimedShot = Context.Character.IsAimingWeapon();
                State.ShotTime = Context.Character.GetActionTime();
                State.PendingPrimaryUntilSeconds = -1.0f;
                State.LastFireTimeSeconds = CurrentTimeSeconds;

                UE_LOG(LogTemp, VeryVerbose,
                    TEXT("[BBBRifle] Shot Equipment=%s Definition=%s Sequence=%d ConfiguredInterval=%.3f ActualInterval=%.3f WorldTime=%.3f"),
                    *Context.Equipment.GetName(), *Context.Definition.GetPathName(), State.FireSequence,
                    Context.Definition.FireInterval, ActualFireInterval, CurrentTimeSeconds);

                // 本机先提交实体的出生输入 再通知装备做额外表现 镜像由独立处理器处理
                const FTransform MuzzleTransform = Context.WeaponMesh.GetSocketTransform(Context.Definition.MuzzleSocketName);
                FBBBRifleProjectileProcessor::SpawnProjectile(Context);

                FBBBRiflePresentationProcessor::EmitShot(Context.Equipment, MuzzleTransform);
            }
        }
    }

}
