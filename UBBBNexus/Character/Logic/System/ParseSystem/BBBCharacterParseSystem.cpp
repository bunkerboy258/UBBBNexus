#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/BBBCharacterParseSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"

void FBBBCharacterParseSystem::Initialize(FBBBCharacterRuntimeData &InData)
{
    Data = &InData;
}

void FBBBCharacterParseSystem::Update() const
{
    if (!Data)
    {
        return;
    }

    FBBBCharacterInputContext Context{Data->Animation.AnimationMontageState,
                                      Data->Aim.AimState,
                                      Data->Locomotion.LocomotionState,
                                      Data->Parse.ControlState,
                                      Data->Interaction.InteractionSelectionState,
                                      Data->Item.ItemOperationState,
                                      Data->External.ReadNetworkIdentityState().bIsMirror,
                                      Data->Parse.CameraState,
                                      Data->Animation.ReadAnimationFactState(),
                                      Data->Interaction.InteractionInputState,
                                      Data->Life.LifeInputState,
                                      Data->Life.ReadLifeState(),
                                      Data->Stamina.StaminaState,
                                      Data->Network.DamageInboxState,
                                      Data->Life.RescueInputState,
                                      Data->Life.ReadRescueState(),
                                      Data->Network.RescueInboxState,
                                      Data->Appearance.InputState,
                                      Data->Interaction.InteractionUseState,
                                      Data->PhysicalPresentation.PhysicalPresentationState,
                                      Data->Pickup.PickupState,
                                      Data->Network.PickupInboxState};
    // 把各系统本次允许写入的状态交给输入处理器 每个包只处理自己那一部分
    InputProcessor.Update(Data->Parse.InputState, Context);
}
