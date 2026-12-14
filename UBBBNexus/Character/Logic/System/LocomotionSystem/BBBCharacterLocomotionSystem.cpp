#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/BBBCharacterLocomotionSystem.h"
#include "BBBWork/UBBBNexus/Character/Config/Locomotion/BBBLocomotionConfig.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/States/BBBCharacterControlState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/BBBCharacterLocomotionDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/Context/BBBCharacterLocomotionUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "Curves/CurveFloat.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/Context/BBBCharacterMovementFactContext.h"

void FBBBCharacterLocomotionSystem::Initialize(
    ACharacter &InCharacter,
    UCharacterMovementComponent &InMovement,
    FBBBCharacterLocomotionDomainState &InRuntimeData,
    const FBBBCharacterControlState &InIntentData,
    const FBBBCharacterLocomotionConfig &InConfig,
    FBBBCharacterRuntimeData &InCharacterData
)
{
    Character = &InCharacter;
    Movement = &InMovement;
    RuntimeData = &InRuntimeData;
    ControlData = &InIntentData;
    Config = &InConfig;
    CharacterData = &InCharacterData;
    StrafeSpeedMapCurve.Reset(InConfig.StrafeSpeedMapCurve.LoadSynchronous());
}

void FBBBCharacterLocomotionSystem::Update()
{
    if (!Character || !Movement || !RuntimeData || !ControlData || !Config || !StrafeSpeedMapCurve || !CharacterData)
    {
        return;
    }

    FBBBCharacterLocomotionUpdateContext Context{
        *Character,
        *Movement,
        RuntimeData->LocomotionState,
        *ControlData,
        *Config,
        *StrafeSpeedMapCurve,
        CharacterData->External.ReadNetworkIdentityState(),
        CharacterData->Animation.ReadAnimationFactState(),
        CharacterData->Life.ReadLifeState(),
        CharacterData->Interaction.ReadInteractionSelectionState().ActiveMainHandInstance.Get(),
        CharacterData->External.ReadWorldState().FrameDeltaSeconds,
        *CharacterData};
    // 恢复胶囊和处理生命状态会改变移动条件 放在普通走跑之前
    RecoveryMovementProcessor.Update(Context);
    LifeMovementProcessor.Update(Context);
    RescueMovementProcessor.Update(Context);
    LocomotionProcessor.Update(Context);
}

void FBBBCharacterLocomotionSystem::CaptureMovementFacts()
{
    if (!Character || !Movement || !CharacterData)
    {
        return;
    }

    FBBBCharacterMovementFactContext Context{
        *Character,
        *Movement,
        *CharacterData,
        CharacterData->External.ReadNetworkIdentityState().bIsMirror};
    MovementFactProcessor.Update(Context);
}

void FBBBCharacterLocomotionSystem::FollowRagdoll()
{
    if (!Character || !Movement || !CharacterData)
    {
        return;
    }
    FBBBCharacterMovementFactContext Context{*Character, *Movement, *CharacterData,
        CharacterData->External.ReadNetworkIdentityState().bIsMirror};
    RagdollFollowProcessor.Update(Context);
}
