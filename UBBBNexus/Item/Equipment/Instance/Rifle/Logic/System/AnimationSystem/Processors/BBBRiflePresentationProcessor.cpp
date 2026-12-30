#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/Processors/BBBRiflePresentationProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/DomainData/Context/BBBRifleAnimationUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Input/AuthorityFact/Animation/FBBBFullBodyMontageAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/AuthorityFact/Animation/FBBBUpperBodyMontageAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/AuthorityFact/Animation/FBBBFullBodyAdditivePreAimMontageAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/AuthorityFact/Animation/FBBBUpperBodyAdditiveMontageAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/AuthorityFact/Animation/FBBBAdditiveHitReactMontageAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"

#include "Components/SkeletalMeshComponent.h"

void FBBBRiflePresentationProcessor::Update(FBBBRifleAnimationUpdateContext &Context)
{
    const auto &Action = Context.RuntimeData.Action.ReadRifleActionState();
    auto &State = Context.RuntimeData.Animation.AnimationState;
    Context.WeaponMesh.SetHiddenInGame(Action.bHide);
    if (Action.bEquippedThisFrame && !Context.Definition.CharacterMotionSet)
    {
        FBBBRiflePresentationProcessor::SubmitCharacterMontage(Context, Context.Definition.CharacterEquipMontage);
    }

    // 第一次镜像快照只建立当前状态 不补播进入视野以前的射击
    // 同一动作可能持续很多帧 只有序号变化才触发一次新的动画表现
    if (State.FireSequence != Action.FireSequence && (Context.bCausal
        || (State.bInitialized && FMath::Abs(Context.Character.GetActionTime() - Action.ShotTime) <= 0.35)))
    {
        const int32 Shots = FMath::Max(1, Action.FireSequence - State.FireSequence);
        State.BurstCount = Action.ShotTime - State.PreviousShotTime < Context.Definition.FireInterval * 1.8
            ? State.BurstCount + Shots : Shots;
        State.RecoilIndex = (Context.Character.bIsCrouched ? 3 : 0) + FMath::Min(State.BurstCount - 1, 2);
        State.PreviousShotTime = Action.ShotTime;
        FBBBRiflePresentationProcessor::PlayFire(Context);
    }

    State.FireSequence = Action.FireSequence;
    State.bInitialized = Context.bCausal || Action.FireRevision != 0;
}

void FBBBRiflePresentationProcessor::EmitShot(ABBBRifleEquipment &Equipment, const FTransform &MuzzleTransform)
{
    Equipment.EmitShot(MuzzleTransform);
}

void FBBBRiflePresentationProcessor::SubmitCharacterMontage(
    const FBBBRifleAnimationUpdateContext &Context, UAnimMontage *Montage)
{
    // 角色动作按槽位交给角色播放 装备自己的动画单独处理
    if (!Montage || !Context.Equipment.IsEquipped())
    {
        return;
    }

    const bool bMirror = !Context.bCausal;

    // 按轨道名选择角色槽位. 同一槽位在本地控制和镜像路径使用不同的输入包.
    // 双轨动作只提交一次 引擎会一起播放全部轨道
    if (!Montage->SlotAnimTracks.IsEmpty())
    {
        const FSlotAnimationTrack &Track = Montage->SlotAnimTracks[0];
        const EBBBCharacterMontageSlot Slot = ABBBCharacter::ClassifyMontageSlot(Track.SlotName);
        if (Slot == EBBBCharacterMontageSlot::FullBody)
        {
            if (bMirror)
            {
                Context.Character.SubmitInput(FBBBFullBodyMontageAuthorityFactPacket{Montage});
                return;
            }

            Context.Character.SubmitInput(FBBBFullBodyMontageLocalControlPacket{Montage});
            return;
        }

        if (Slot == EBBBCharacterMontageSlot::UpperBody)
        {
            if (bMirror)
            {
                Context.Character.SubmitInput(FBBBUpperBodyMontageAuthorityFactPacket{Montage});
                return;
            }

            Context.Character.SubmitInput(FBBBUpperBodyMontageLocalControlPacket{Montage});
            return;
        }

        if (Slot == EBBBCharacterMontageSlot::FullBodyAdditivePreAim)
        {
            if (bMirror)
            {
                Context.Character.SubmitInput(FBBBFullBodyAdditivePreAimMontageAuthorityFactPacket{Montage});
                return;
            }

            Context.Character.SubmitInput(FBBBFullBodyAdditivePreAimMontageLocalControlPacket{Montage});
            return;
        }

        if (Slot == EBBBCharacterMontageSlot::UpperBodyAdditive)
        {
            if (bMirror)
            {
                Context.Character.SubmitInput(FBBBUpperBodyAdditiveMontageAuthorityFactPacket{Montage});
                return;
            }

            Context.Character.SubmitInput(FBBBUpperBodyAdditiveMontageLocalControlPacket{Montage});
            return;
        }

        if (Slot == EBBBCharacterMontageSlot::AdditiveHitReact)
        {
            if (bMirror)
            {
                Context.Character.SubmitInput(FBBBAdditiveHitReactMontageAuthorityFactPacket{Montage});
                return;
            }

            Context.Character.SubmitInput(FBBBAdditiveHitReactMontageLocalControlPacket{Montage});
            return;
        }

        ensureMsgf(false, TEXT("装备蒙太奇使用未注册角色槽位 %s"), *Track.SlotName.ToString());
    }
}

//// 装备动画直接提交给装备动画实例 不经过角色的输入槽位

void FBBBRiflePresentationProcessor::PlayEquipmentMontage(
    const FBBBRifleAnimationUpdateContext &Context, UAnimMontage *Montage, float Entry)
{
    UBBBEquipmentAnimInstance *Animation = Context.Equipment.GetEquipmentAnimationInstance();
    if (ensureMsgf(Animation && Montage, TEXT("装备表现缺少动画实例或蒙太奇")))
    {
        Animation->PlayEquipmentMontage(*Montage, Entry);
    }
}

void FBBBRiflePresentationProcessor::PlayFire(const FBBBRifleAnimationUpdateContext &Context)
{
    PlayEquipmentMontage(Context, Context.Definition.EquipmentFireMontage);

}
