#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterGetUpAnimationProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/Context/BBBCharacterAnimationUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBCharacterAnimationConfig.h"
#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"

namespace
{
enum class EGetUpOrientation : uint8
{
    Front,
    Back,
    Left,
    Right
};

/** 通过躯干与骨盆几何位置直接判定布娃娃倒地朝向（无骨骼轴向假设，零 PoseSearch） */
EGetUpOrientation DetectRagdollOrientation(const USkeletalMeshComponent &Mesh)
{
    const FVector PelvisPos = Mesh.GetSocketLocation(TEXT("pelvis"));
    const FVector SpinePos = Mesh.GetSocketLocation(TEXT("spine_03"));
    const FVector ThighLPos = Mesh.GetSocketLocation(TEXT("thigh_l"));
    const FVector ThighRPos = Mesh.GetSocketLocation(TEXT("thigh_r"));

    const FVector TorsoUp = (SpinePos - PelvisPos).GetSafeNormal();
    const FVector HipRight = (ThighRPos - ThighLPos).GetSafeNormal();
    const FVector ChestForward = FVector::CrossProduct(HipRight, TorsoUp).GetSafeNormal();

    if (ChestForward.Z <= -0.5f)
    {
        return EGetUpOrientation::Front;
    }
    if (ChestForward.Z >= 0.5f)
    {
        return EGetUpOrientation::Back;
    }
    return HipRight.Z >= 0.0f ? EGetUpOrientation::Left : EGetUpOrientation::Right;
}

UAnimMontage *PickDirectionalMontage(const FBBBGetUpDirectionalMontages &Set, const EGetUpOrientation Orientation)
{
    switch (Orientation)
    {
    case EGetUpOrientation::Front:
        if (Set.Front) return Set.Front.Get();
        break;
    case EGetUpOrientation::Back:
        if (Set.Back) return Set.Back.Get();
        break;
    case EGetUpOrientation::Left:
        if (Set.Left) return Set.Left.Get();
        break;
    case EGetUpOrientation::Right:
        if (Set.Right) return Set.Right.Get();
        break;
    }
    if (Set.Front) return Set.Front.Get();
    if (Set.Back) return Set.Back.Get();
    if (Set.Left) return Set.Left.Get();
    return Set.Right.Get();
}
}

void FBBBCharacterGetUpAnimationProcessor::Update(FBBBCharacterAnimationUpdateContext &Context) const
{
    auto &State = Context.RuntimeData.Animation.GetUpAnimationState;
    const auto &Physical = Context.RuntimeData.PhysicalPresentation.ReadPhysicalPresentationState();
    const auto &Result = Physical.RagdollSnapshot;
    auto &Anim = Context.AnimationInstance;
    auto &Mesh = Context.CharacterMesh;
    const bool bShouldFlail = Physical.bRagdoll && Physical.bFallRagdoll && !Physical.bFallLanded
        && !Context.RuntimeData.Life.ReadRescueState().bReceiving;
    if (bShouldFlail)
    {
        const auto &Flails = Context.AnimationConfig.FallFlailMontages;
        if (!State.ActiveFallFlailMontage && !Flails.IsEmpty())
        {
            UAnimMontage *FlailMontage = Flails[static_cast<int32>(Result.Episode % Flails.Num())].Get();
            if (FlailMontage && Anim.RegisterMontageContribution(BBBCharacterMontageSlots::FullBody, FlailMontage))
            {
                State.ActiveFallFlailMontage = FlailMontage;
            }
        }
    }
    else if (State.ActiveFallFlailMontage)
    {
        Anim.Montage_Stop(0.1f, State.ActiveFallFlailMontage);
        State.ActiveFallFlailMontage = nullptr;
    }

    if (Physical.bRagdoll)
    {
        // 保留真实物理姿态 选片不读取停留在进入布娃娃之前的运动历史
        if (!Physical.bCanGetUp || !Physical.bGetUpRequested)
        {
            State.SelectedEpisode = 0;
            State.SelectedMontage = nullptr;
        }
        if (Physical.bGetUpRequested && Physical.bCanGetUp
            && State.SelectedEpisode != Result.Episode)
        {
            const auto &Control = Context.RuntimeData.Parse.ReadControlState();
            const bool bHasMoveInput = !Control.MoveWorld.IsNearlyZero();
            const EGetUpOrientation Orientation = DetectRagdollOrientation(Mesh);
            UAnimMontage *Picked = nullptr;
            if (Physical.bGetUpCrouched)
            {
                Picked = PickDirectionalMontage(Context.AnimationConfig.GetUpCrouch, Orientation);
            }
            else if (bHasMoveInput && (Control.bJump || (Physical.bFallRagdoll && Control.bRun)))
            {
                Picked = (Orientation == EGetUpOrientation::Left || Orientation == EGetUpOrientation::Front)
                    ? (Context.AnimationConfig.GetUpRollLeft ? Context.AnimationConfig.GetUpRollLeft.Get() : Context.AnimationConfig.GetUpRollRight.Get())
                    : (Context.AnimationConfig.GetUpRollRight ? Context.AnimationConfig.GetUpRollRight.Get() : Context.AnimationConfig.GetUpRollLeft.Get());
                if (!Picked)
                {
                    Picked = PickDirectionalMontage(Context.AnimationConfig.GetUpRun, Orientation);
                }
            }
            else if (bHasMoveInput && Control.bRun)
            {
                Picked = PickDirectionalMontage(Context.AnimationConfig.GetUpRun, Orientation);
            }
            else if (bHasMoveInput)
            {
                Picked = PickDirectionalMontage(Context.AnimationConfig.GetUpWalk, Orientation);
            }
            if (!Picked)
            {
                Picked = PickDirectionalMontage(Context.AnimationConfig.GetUpStand, Orientation);
            }
            if (!Picked)
            {
                Picked = Physical.bGetUpCrouched
                    ? Context.AnimationConfig.RecoverCrouchMontage.Get()
                    : Context.AnimationConfig.RecoverStandMontage.Get();
            }
            if (Picked)
            {
                State.SelectedMontage = Picked;
                State.SelectedTime = 0.0f;
                State.SelectedEpisode = Result.Episode;
            }
        }
    }
    if (Result.Phase != EBBBCharacterPhysicalPhase::Recovering && State.bRootMotionOverride)
    {
        Anim.SetRootMotionMode(static_cast<ERootMotionMode::Type>(State.PreviousRootMotionMode));
        State.bRootMotionOverride = false;
    }
    if (Result.Transition == State.AppliedTransition)
    {
        if (Result.Phase != EBBBCharacterPhysicalPhase::Recovering || !Result.GetUpMontage)
        {
            return;
        }
        const FAnimMontageInstance *MontageInstance = Anim.GetInstanceForMontage(Result.GetUpMontage);
        State.bGetUpBlendOutComplete = !MontageInstance
            || (MontageInstance->IsStopped() && MontageInstance->GetWeight() <= UE_KINDA_SMALL_NUMBER);
        // 起身动作覆盖全身后切回正常底姿 让自然淡出直接接回运动
        if (State.bUseRecoveryPose && (!MontageInstance || MontageInstance->IsStopped()
            || MontageInstance->GetWeight() >= 1.0f - UE_KINDA_SMALL_NUMBER))
        {
            State.bUseRecoveryPose = false;
        }
        if (MontageInstance && MontageInstance->IsActive()
            && FMath::Abs(MontageInstance->GetPosition() - Result.GetUpPosition) > 0.2f)
        {
            Anim.Montage_SetPosition(Result.GetUpMontage, Result.GetUpPosition);
        }
        return;
    }
    State.bGetUpBlendOutComplete = false;
    if (Result.Phase != EBBBCharacterPhysicalPhase::Recovering)
    {
        State.bUseRecoveryPose = false;
        State.AppliedTransition = Result.Transition;
        return;
    }
    if (!ensureMsgf(Result.GetUpMontage, TEXT("起身阶段缺少已选定动作")))
    {
        return;
    }
    State.RecoveryPose = Physical.ExitPose;
    State.CaptureMeshTransform = Physical.RagdollMeshTransform;
    if (State.RecoveryPose.bIsValid && !State.RecoveryPose.LocalTransforms.IsEmpty())
    {
        // 网格重新挂回胶囊之后只重定位快照根变换 保持所有物理骨骼世界姿态连续
        State.RecoveryPose.LocalTransforms[0] = State.RecoveryPose.LocalTransforms[0]
            * State.CaptureMeshTransform.GetRelativeTransform(Mesh.GetComponentTransform());
    }
    if (!State.bRootMotionOverride)
    {
        State.PreviousRootMotionMode = static_cast<uint8>(Anim.RootMotionMode);
        State.bRootMotionOverride = true;
    }
    Anim.SetRootMotionMode(ERootMotionMode::RootMotionFromMontagesOnly);
    if (Anim.RegisterMontageContribution(BBBCharacterMontageSlots::FullBody, Result.GetUpMontage))
    {
        Anim.Montage_SetPosition(Result.GetUpMontage, Result.GetUpPosition);
        State.bUseRecoveryPose = State.RecoveryPose.bIsValid;
        State.AppliedTransition = Result.Transition;
    }
}
