#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/Processors/BBBViewHeightProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/DomainData/Context/BBBCharacterCameraContext.h"
#include "BBBWork/UBBBNexus/Player/Camera/BBBPlayerCameraSystem.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/CapsuleComponent.h"


void FBBBViewHeightProcessor::Update(FBBBCharacterCameraContext &Context)
{
    auto &CameraSystem = Context.Output;
    const float DeltaSeconds = Context.DeltaSeconds;
    const bool bAiming = Context.Data.Life.ReadLifeState().bActionsAllowed
        && Context.Data.Parse.ReadControlState().bAim;
    CameraSystem.AimBlendProgress = FMath::FInterpConstantTo(
        CameraSystem.AimBlendProgress, bAiming ? 1.0f : 0.0f, FMath::Max(DeltaSeconds, 0.0f),
        1.0f / FMath::Max(CameraSystem.AimBlendDuration, 0.01f));
    Context.AimAlpha = FMath::SmoothStep(0.0f, 1.0f, CameraSystem.AimBlendProgress);

    const UCapsuleComponent *Capsule = CameraSystem.Character->GetCapsuleComponent();
    const float CapsuleHalfHeight = Capsule->GetScaledCapsuleHalfHeight();
    if (CapsuleHalfHeight != CameraSystem.CapsuleHeightBlendTarget)
    {
        CameraSystem.CapsuleHeightBlendStart = CameraSystem.SmoothedCapsuleHalfHeight;
        CameraSystem.CapsuleHeightBlendTarget = CapsuleHalfHeight;
        CameraSystem.CapsuleHeightBlendElapsed = 0.0f;
    }

    const float BlendDuration = FMath::Max(CameraSystem.StanceHeightBlendDuration, 0.01f);
    CameraSystem.CapsuleHeightBlendElapsed = FMath::Min(
        CameraSystem.CapsuleHeightBlendElapsed + FMath::Max(DeltaSeconds, 0.0f), BlendDuration);
    const float HeightAlpha = FMath::SmoothStep(0.0f, 1.0f,
        CameraSystem.CapsuleHeightBlendElapsed / BlendDuration);
    CameraSystem.SmoothedCapsuleHalfHeight = FMath::Lerp(
        CameraSystem.CapsuleHeightBlendStart, CameraSystem.CapsuleHeightBlendTarget, HeightAlpha);

    const auto &Locomotion = CameraSystem.Character->GetCharacterConfig().Locomotion;
    const float ShapeScale = Capsule->GetShapeScale();
    const float StandingHeight = Locomotion.CapsuleHalfHeight * ShapeScale;
    const float CrouchedHeight = Locomotion.CrouchedHalfHeight * ShapeScale;
    Context.CrouchAlpha = FMath::Clamp(
        (StandingHeight - CameraSystem.SmoothedCapsuleHalfHeight) / FMath::Max(StandingHeight - CrouchedHeight, 1.0f),
        0.0f, 1.0f);
    Context.Location = CameraSystem.Character->GetActorLocation();
    Context.Location.Z += CameraSystem.SmoothedCapsuleHalfHeight - CapsuleHalfHeight;
}
