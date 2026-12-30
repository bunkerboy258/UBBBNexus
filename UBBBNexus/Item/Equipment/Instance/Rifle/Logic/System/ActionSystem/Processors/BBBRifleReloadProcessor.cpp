#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleReloadProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/Context/BBBRifleActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleActionLifecycleProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentSecondaryLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"

void FBBBRifleReloadProcessor::Update(FBBBRifleActionUpdateContext &Context)
{
    const auto &Input = Context.RuntimeData.Action.ReadRifleActionInputState();
    auto &State = Context.RuntimeData.Action.ActionState;

    State.bReloadCompletedThisFrame = false;
    const bool bHandling = Context.Character.GetHandAction().IsActive();
    const bool bInterrupted = bHandling || !Context.Character.IsItemUsable() || !Context.Equipment.IsEquipped();
    if (State.bIsReloading && bInterrupted)
    {
        FBBBRifleActionLifecycleProcessor::Stop(Context.RuntimeData);
        return;
    }

    // 插匣只提交一次弹药 复握前仍处于本次换弹流程
    if (Input.bLoadMagazineRequested && State.bIsReloading && !State.bMagazineInserted)
    {
        State.LoadedAmmo = State.AmmoCapacity;
        State.bMagazineInserted = true;
        if (!Context.Definition.CharacterMotionSet)
        {
            State.bIsReloading = false;
            State.bReloadCompletedThisFrame = true;
        }
    }
    if (Input.bInterruptReloadRequested && State.bIsReloading)
    {
        const bool bLoaded = State.bMagazineInserted;
        FBBBRifleActionLifecycleProcessor::Stop(Context.RuntimeData);
        State.bReloadCompletedThisFrame = bLoaded;
        return;
    }
    if (bInterrupted || State.bHide || State.bEquippedThisFrame || State.bIsReloading)
    {
        return;
    }

    if (Input.bPrimaryRequested && State.LoadedAmmo == 0 && !State.bFireBlocked && !Input.bReloadRequested)
    {
        Context.Equipment.SubmitInput(FBBBEquipmentSecondaryLocalControlPacket<>{});
    }

    if (Input.bReloadRequested && State.LoadedAmmo < State.AmmoCapacity)
    {
        const uint8 Pose = (Context.Character.bIsCrouched ? 2 : 0) + (Context.Character.IsShoulderingWeapon() ? 1 : 0);
        if (ensureMsgf(Context.Definition.BodyReload(Pose) && Context.Definition.WeaponReload(Pose),
            TEXT("步枪换弹缺少角色或装备蒙太奇")))
        {
            State.ReloadPose = Pose;
            State.ReloadStartTime = Context.Character.GetActionTime();
            State.bIsReloading = true;
            State.bMagazineInserted = false;
            State.PendingPrimaryUntilSeconds = -1.0f;
            ++State.ReloadSequence;
        }
    }
}
