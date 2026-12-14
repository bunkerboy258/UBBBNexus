#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterGetUpAnimationProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/Context/BBBCharacterAnimationUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBCharacterAnimationConfig.h"
#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "PoseSearch/PoseSearchHistory.h"
#include "PoseSearch/PoseSearchLibrary.h"
#include "PoseSearch/PoseSearchResult.h"

namespace
{
/** 将已经完成物理混合的网格姿态提供给标准姿态搜索接口 */
class FGetUpPoseProvider final : public UE::PoseSearch::IComponentSpacePoseProvider
{
public:
    /** @param InMesh 当前身体网格 */
    explicit FGetUpPoseProvider(const USkeletalMeshComponent &InMesh) : Mesh(InMesh) {}
    const USkeleton *GetSkeletonAsset() const override { return Mesh.GetSkeletalMeshAsset()->GetSkeleton(); }
    FTransform CalculateComponentSpaceTransform(FSkeletonPoseBoneIndex Index) override
    {
        return Mesh.GetSocketTransform(GetSkeletonAsset()->GetReferenceSkeleton().GetBoneName(Index.GetInt()), RTS_Component);
    }
private:
    const USkeletalMeshComponent &Mesh;
};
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
            UPoseSearchDatabase *Database = nullptr;
            if (Physical.bGetUpCrouched)
            {
                Database = Context.AnimationConfig.GetUpCrouchDatabase.Get();
            }
            else if (bHasMoveInput && (Control.bJump || (Physical.bFallRagdoll && Control.bRun)))
            {
                Database = Context.AnimationConfig.GetUpRollDatabase.Get();
                if (!Database)
                {
                    Database = Context.AnimationConfig.GetUpRunDatabase.Get();
                }
            }
            else if (bHasMoveInput && Control.bRun)
            {
                Database = Context.AnimationConfig.GetUpRunDatabase.Get();
            }
            else if (bHasMoveInput)
            {
                Database = Context.AnimationConfig.GetUpWalkDatabase.Get();
            }
            if (!Database)
            {
                Database = Context.AnimationConfig.GetUpStandDatabase.Get();
            }
            if (!ensureMsgf(Database, TEXT("起身搜索库尚未配置")))
            {
                return;
            }
            UE::PoseSearch::FPoseHistory History;
            History.Initialize_AnyThread(2, 0.0f);
            FGetUpPoseProvider Provider(Mesh);
            TArray<FBoneIndexType> Bones;
            const int32 Count = Provider.GetSkeletonAsset()->GetReferenceSkeleton().GetNum();
            for (int32 Index = 0; Index < Count; ++Index)
            {
                Bones.Add(static_cast<FBoneIndexType>(Index));
            }
            History.EvaluateComponentSpace_AnyThread(0.0f, Provider, false, 0.0f, 0.0f, 0.0f, true, true, Bones);
            const UObject *Contexts[] = {&Anim};
            const UE::PoseSearch::FRole Roles[] = {UE::PoseSearch::DefaultRole};
            const UE::PoseSearch::IPoseHistory *Histories[] = {&History};
            const UObject *Assets[] = {Database};
            const auto Match = UPoseSearchLibrary::MotionMatch(Contexts, Roles, Histories, Assets,
                FPoseSearchContinuingProperties(), FPoseSearchFutureProperties(), FPoseSearchEvent());
            if (Match.IsValid())
            {
                auto *Sequence = const_cast<UAnimSequence *>(Cast<UAnimSequence>(Match.GetCurrentResultAnimationAsset()));
                const auto *Montage = Context.AnimationConfig.GetUpMontages.Find(Sequence);
                if (Montage && *Montage)
                {
                    State.SelectedMontage = *Montage;
                    State.SelectedTime = Match.GetAssetTime();
                    State.SelectedEpisode = Result.Episode;
                }
            }
            // 找不到合适的起身片段时尝试默认动作
            if (State.SelectedEpisode != Result.Episode || !State.SelectedMontage)
            {
                UAnimMontage *Fallback = Physical.bGetUpCrouched
                    ? Context.AnimationConfig.RecoverCrouchMontage.Get()
                    : Context.AnimationConfig.RecoverStandMontage.Get();
                if (!Fallback)
                {
                    for (const auto &Pair : Context.AnimationConfig.GetUpMontages)
                    {
                        if (Pair.Value)
                        {
                            Fallback = Pair.Value.Get();
                            break;
                        }
                    }
                }
                if (Fallback)
                {
                    State.SelectedMontage = Fallback;
                    State.SelectedTime = 0.0f;
                    State.SelectedEpisode = Result.Episode;
                }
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
