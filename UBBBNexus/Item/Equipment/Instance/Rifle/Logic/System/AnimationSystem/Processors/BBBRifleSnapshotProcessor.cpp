#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/Processors/BBBRifleSnapshotProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/DomainData/Context/BBBRifleAnimationUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Animation/BBBRifleAnimInstance.h"
#include "Engine/World.h"

void FBBBRifleSnapshotProcessor::Update(FBBBRifleAnimationUpdateContext &Context)
{
    const auto &Action = Context.RuntimeData.Action.ReadRifleActionState();
    const auto &State = Context.RuntimeData.Animation.ReadRifleAnimationState();

    UBBBRifleAnimInstance *Animation = Cast<UBBBRifleAnimInstance>(Context.Equipment.GetEquipmentAnimationInstance());
    if (!ensureMsgf(Animation, TEXT("步枪动画蓝图必须继承 UBBBRifleAnimInstance")))
    {
        return;
    }

    Animation->PublishRecoilFacts(
        Context.Definition.RecoilPitchCurve, Context.Definition.RecoilYawCurve,
        Context.Definition.FireInterval, Context.Definition.RecoilReturnSpeed,
        Context.Definition.HipFireSettings.RecoilScale, Context.Definition.AimFireSettings.RecoilScale,
        Context.Definition.CrouchedModifiers.RecoilScale, Context.Definition.AirborneModifiers.RecoilScale,
        true, Action.LoadedAmmo > 0 && !Action.bFireBlocked && !Action.bIsReloading,
        Action.bEquippedThisFrame);
    Animation->PublishAnimationFacts(State.Pose);
    Animation->PublishRifleSnapshot(
        Action.LoadedAmmo,
        Action.AmmoCapacity,
        Action.bIsReloading,
        FMath::Max(0.0, Context.World.GetTimeSeconds() - Action.LastFireTimeSeconds),
        Action.FireSequence,
        Context.World.GetTimeSeconds(),
        Context.Definition.RecoilImpulses.IsValidIndex(State.RecoilIndex)
            ? Context.Definition.RecoilImpulses[State.RecoilIndex].Get() : Context.Definition.CharacterRecoilAnimation.Get(),
        Context.Definition);
}
