#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/BBBCharacterCameraSystem.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "GameFramework/PlayerController.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/DomainData/Context/BBBCharacterCameraContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Player/Camera/BBBPlayerCameraSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/Processors/BBBCharacterViewProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/Processors/BBBCharacterCameraImpulseProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/Processors/BBBViewHeightProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/Processors/BBBFirstPersonProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/Processors/BBBThirdPersonProcessor.h"

void FBBBCharacterCameraSystem::Update()
{
    if (Data)
    {
        FBBBCharacterViewProcessor::Update(*Data);
    }
}

void FBBBCharacterCameraSystem::UpdateView()
{
    if (!Data)
    {
        return;
    }
    const auto &View = Data->Camera.ReadCharacterViewState();
    auto *Output = View.Output.Get();
    if (!Output || !Output->Character.IsValid() || !Output->Controller.IsValid())
    {
        return;
    }
    FBBBCharacterCameraContext Context{*Data, *Output, Data->External.ReadWorldState().FrameDeltaSeconds};
    FBBBCharacterCameraImpulseProcessor::Update(Context);
    FBBBViewHeightProcessor::Update(Context);
    if (View.Mode == EBBBCharacterCameraMode::FirstPerson)
    {
        FBBBFirstPersonProcessor::Update(Context);
    }
    else
    {
        FBBBThirdPersonProcessor::Update(Context);
    }
}
