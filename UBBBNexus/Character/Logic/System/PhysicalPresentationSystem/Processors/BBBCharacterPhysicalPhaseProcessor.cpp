#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/Processors/BBBCharacterPhysicalPhaseProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/DomainData/Context/BBBCharacterPhysicalPresentationUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"

void FBBBCharacterPhysicalPhaseProcessor::Update(FBBBCharacterPhysicalPresentationUpdateContext &Context) const
{
    auto &State = Context.Data.PhysicalPresentation.PhysicalPresentationState;
    auto &Result = State.RagdollSnapshot;
    const auto &Life = Context.Data.Life.ReadLifeState();
    const bool bMirror = Context.Data.External.ReadNetworkIdentityState().bIsMirror;
    if (!Life.bInitialized)
    {
        return;
    }
    // 由控制角色的一方决定何时倒下和起身 镜像跟随收到的阶段
    if (!bMirror)
    {
        if (Life.Phase == EBBBCharacterLifePhase::Downed)
        {
            State.bWasDowned = true;
            if (Result.Phase == EBBBCharacterPhysicalPhase::Recovering)
            {
                State.bRagdollRequested = true;
            }
        }
        if (State.bWasDowned && Life.Phase == EBBBCharacterLifePhase::Alive && State.bRagdoll)
        {
            State.bGetUpRequested = true;
            State.bWasDowned = false;
        }
        if (State.bWasDowned && Life.Phase == EBBBCharacterLifePhase::Alive && !State.bRagdoll)
        {
            const auto &Config = Context.Character.GetCharacterConfig();
            UAnimMontage *Montage = Life.bRecoveryCrouched
                ? Config.Animation.RecoverCrouchMontage.Get() : Config.Animation.RecoverStandMontage.Get();
            if (ensureMsgf(Montage, TEXT("获救起身动作未配置")))
            {
                Context.Mesh.SnapshotPose(State.ExitPose);
                State.RagdollMeshTransform = Context.Mesh.GetComponentTransform();
                Result.RecoveryTransform = Context.Character.GetActorTransform();
                const auto *Capsule = Context.Character.GetCapsuleComponent();
                const float Height = Life.bRecoveryCrouched ? Config.Locomotion.CrouchedHalfHeight : Config.Locomotion.CapsuleHalfHeight;
                Result.RecoveryTransform.AddToTranslation(FVector(0, 0,
                    (Height - Capsule->GetUnscaledCapsuleHalfHeight()) * Capsule->GetShapeScale()));
                Result.bRecoveryCrouched = Life.bRecoveryCrouched;
                Result.Phase = EBBBCharacterPhysicalPhase::Recovering;
                Result.GetUpMontage = Montage;
                Result.GetUpPosition = 0.0f;
                ++Result.Episode;
                ++Result.Transition;
                ++Result.Revision;
                State.bWasDowned = false;
            }
        }
        const auto &Animation = Context.Data.Animation.ReadGetUpAnimationState();
        if (State.bGetUpComplete)
        {
            if (State.bRagdollRequested || Life.Phase != EBBBCharacterLifePhase::Alive
                || Result.Phase != EBBBCharacterPhysicalPhase::Recovering)
            {
                State.bGetUpComplete = false;
            }
            else if (Animation.AppliedTransition == Result.Transition && Animation.bGetUpBlendOutComplete)
            {
                // 结束通知可以早于淡出完成 全身起身姿势退出后才恢复移动与朝向
                Result.Phase = EBBBCharacterPhysicalPhase::Animated;
                Result.RecoveryTransform = Context.Character.GetActorTransform();
                State.bGetUpComplete = false;
                ++Result.Transition;
                ++Result.Revision;
            }
        }
        if (State.bRagdoll && State.bGetUpRequested && State.bCanGetUp && !State.bRagdollRequested
            && Life.Phase == EBBBCharacterLifePhase::Alive && Animation.SelectedMontage
            && Animation.SelectedEpisode == Result.Episode)
        {
            Result.Phase = EBBBCharacterPhysicalPhase::Recovering;
            Result.RecoveryTransform = State.GetUpTransform;
            Result.bRecoveryCrouched = State.bGetUpCrouched;
            Result.GetUpMontage = Animation.SelectedMontage;
            Result.GetUpPosition = Animation.SelectedTime;
            State.bGetUpRequested = false;
            State.GetUpWaitSince = -1.0;
            State.RagdollEnteredAt = 0.0;
            State.KnockdownImmuneUntil = Context.Data.External.ReadWorldState().WorldTimeSeconds + 1.8;
            ++Result.Transition;
            ++Result.Revision;
        }
    }
    if (State.bRagdoll && Result.Phase != EBBBCharacterPhysicalPhase::Ragdoll)
    {
        Context.Mesh.SnapshotPose(State.ExitPose);
        State.RagdollMeshTransform = Context.Mesh.GetComponentTransform();
        Context.Mesh.SetAllBodiesSimulatePhysics(false);
        Context.Mesh.SetSimulatePhysics(false);
        Context.Mesh.SetAllBodiesPhysicsBlendWeight(0.0f);
        // 退出全身物理后恢复资产的逐刚体重力设置 不改变局部受击的表现
        if (const UPhysicsAsset *Asset = Context.Mesh.GetPhysicsAsset())
        {
            for (const USkeletalBodySetup *Setup : Asset->SkeletalBodySetups)
            {
                if (Setup)
                {
                    if (FBodyInstance *Body = Context.Mesh.GetBodyInstance(Setup->BoneName))
                    {
                        Body->SetEnableGravity(Setup->DefaultInstance.bEnableGravity);
                    }
                }
            }
        }
        Context.PhysicalAnimation.SetSkeletalMeshComponent(&Context.Mesh);
        Context.PhysicalAnimation.SetStrengthMultiplyer(1.0f);
        Context.Mesh.AttachToComponent(Context.Character.GetCapsuleComponent(), FAttachmentTransformRules::KeepWorldTransform);
        const auto *DefaultMesh = Context.Character.GetClass()->GetDefaultObject<ABBBCharacter>()->GetMesh();
        Context.Mesh.SetCollisionProfileName(DefaultMesh->GetCollisionProfileName());
        Context.Mesh.bPauseAnims = false;
        State.bRagdoll = false;
        State.bRagdollRequested = false;
        State.bFallFlailActive = false;
    }
    if (bMirror && !State.bRagdoll && Result.Phase == EBBBCharacterPhysicalPhase::Recovering
        && Context.Data.Locomotion.ReadLocomotionState().AppliedPhysicalTransition != Result.Transition)
    {
        Context.Mesh.SnapshotPose(State.ExitPose);
        State.RagdollMeshTransform = Context.Mesh.GetComponentTransform();
    }
    if (State.bRagdoll)
    {
        const bool bReceivingRescue = Context.Data.Life.ReadRescueState().bReceiving;
        const bool bFallFlail = State.bFallRagdoll && !State.bFallLanded && !bReceivingRescue;
        // 救援与高处失重挣扎期间保持动画求值 撞地后立刻恢复自由布娃娃
        Context.Mesh.bPauseAnims = !bReceivingRescue && !bFallFlail;
        if (bFallFlail && !State.bFallFlailActive)
        {
            FPhysicalAnimationData FlailDrive;
            FlailDrive.bIsLocalSimulation = true;
            FlailDrive.OrientationStrength = 120.0f;
            FlailDrive.AngularVelocityStrength = 18.0f;
            FlailDrive.PositionStrength = 0.0f;
            FlailDrive.VelocityStrength = 0.0f;
            FlailDrive.MaxLinearForce = 0.0f;
            FlailDrive.MaxAngularForce = 0.0f;
            Context.PhysicalAnimation.SetSkeletalMeshComponent(&Context.Mesh);
            Context.PhysicalAnimation.ApplyPhysicalAnimationSettingsBelow(TEXT("pelvis"), FlailDrive, false);
            Context.PhysicalAnimation.SetStrengthMultiplyer(1.0f);
            Context.PhysicalAnimation.SetComponentTickEnabled(true);
            State.bFallFlailActive = true;
        }
        else if (!bFallFlail && State.bFallFlailActive)
        {
            Context.PhysicalAnimation.SetStrengthMultiplyer(0.0f);
            Context.PhysicalAnimation.SetComponentTickEnabled(false);
            Context.PhysicalAnimation.SetSkeletalMeshComponent(nullptr);
            State.bFallFlailActive = false;
        }
    }
}
