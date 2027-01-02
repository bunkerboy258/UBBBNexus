#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/Processors/BBBThirdPersonProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/DomainData/Context/BBBCharacterCameraContext.h"
#include "BBBWork/UBBBNexus/Player/Camera/BBBPlayerCameraSystem.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void FBBBThirdPersonProcessor::Update(FBBBCharacterCameraContext &Context)
{
    auto &CameraSystem = Context.Output;
    const float AimAlpha = Context.AimAlpha;
    const float CrouchAlpha = Context.CrouchAlpha;
    CameraSystem.Boom->bDoCollisionTest = true;
    CameraSystem.Camera->PostProcessSettings.bOverride_MotionBlurAmount = false;
    if (CameraSystem.InnerOutlineInstance)
    {
        CameraSystem.Camera->PostProcessSettings.AddBlendable(CameraSystem.InnerOutlineInstance.Get(), 1.0f);
    }
    auto Rotation = Context.Rotation;
    Rotation.Roll += CameraSystem.RecoilOffset.Z;
    Rotation += FRotator(CameraSystem.VisualImpulse.X, CameraSystem.VisualImpulse.Y, CameraSystem.VisualImpulse.Z);
    CameraSystem.SetActorLocationAndRotation(Context.Location, Rotation);
    const float AimHeight = CameraSystem.AimPivotHeight - CameraSystem.AimCrouchPivotDrop * CrouchAlpha;
    CameraSystem.Boom->TargetArmLength = FMath::Lerp(CameraSystem.HipArmLength, CameraSystem.AimArmLength, AimAlpha);
    CameraSystem.Boom->TargetOffset = FVector(0.0f, 0.0f, FMath::Lerp(CameraSystem.HipPivotHeight, AimHeight, AimAlpha));
    CameraSystem.Boom->SocketOffset = FVector(0.0f, FMath::Lerp(CameraSystem.HipShoulderOffset, CameraSystem.AimShoulderOffset, AimAlpha), 0.0f);
    CameraSystem.Camera->SetFieldOfView(FMath::Lerp(CameraSystem.HipFieldOfView, CameraSystem.AimFieldOfView, AimAlpha));

    if (!CameraSystem.Controller.IsValid() || !CameraSystem.Controller->IsLocalController())
    {
        return;
    }

    const bool bApplyAimDepthOfField = AimAlpha > UE_KINDA_SMALL_NUMBER;
    FPostProcessSettings &PostProcess = CameraSystem.Camera->PostProcessSettings;
    PostProcess.bOverride_DepthOfFieldEnabled = bApplyAimDepthOfField;
    PostProcess.bOverride_DepthOfFieldFocalDistance = bApplyAimDepthOfField;
    // 这里只调整对焦距离 开启物理相机曝光时修改光圈也会改变画面亮度
    PostProcess.bOverride_DepthOfFieldFstop = false;
    PostProcess.bOverride_DepthOfFieldDepthBlurRadius = bApplyAimDepthOfField;
    if (bApplyAimDepthOfField)
    {
        PostProcess.DepthOfFieldEnabled = true;
        PostProcess.DepthOfFieldFocalDistance = CameraSystem.AimFocusDistance;
        PostProcess.DepthOfFieldDepthBlurRadius = 0.0f;
    }
}
