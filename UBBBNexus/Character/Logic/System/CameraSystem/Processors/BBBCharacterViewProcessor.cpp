#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/Processors/BBBCharacterViewProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/DomainData/Context/BBBCharacterCameraContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Player/Camera/BBBPlayerCameraSystem.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

void FBBBCharacterViewProcessor::Update(FBBBCharacterRuntimeData &Data)
{
    auto &View = Data.Camera.View;
    const auto &Request = Data.Parse.ReadCameraState();
    auto *Output = Request.Output.Get();
    if (!Output || !Output->Controller.IsValid() || Output->Controller->GetViewTarget() != Output)
    {
        View.Mode = EBBBCharacterCameraMode::None;
        View.Output.Reset();
        View.SwitchRevision = Request.SwitchRevision;
        return;
    }
    const auto Previous = View.Mode;
    if (View.Output.Get() != Output)
    {
        View.Output = Output;
        View.Mode = EBBBCharacterCameraMode::ThirdPerson;
    }
    if ((View.SwitchRevision ^ Request.SwitchRevision) & 1)
    {
        View.Mode = View.Mode == EBBBCharacterCameraMode::FirstPerson
            ? EBBBCharacterCameraMode::ThirdPerson : EBBBCharacterCameraMode::FirstPerson;
    }
    View.SwitchRevision = Request.SwitchRevision;
    if (!Data.Life.ReadLifeState().bActionsAllowed)
    {
        View.Mode = EBBBCharacterCameraMode::ThirdPerson;
    }
    if (Previous != View.Mode)
    {
        View.bGrounded = false;
        View.StepOffset = 0;
        Output->ResetAimDepth();
        if (auto *Manager = Output->Controller->PlayerCameraManager.Get())
        {
            Manager->SetGameCameraCutThisFrame();
        }
    }
}
