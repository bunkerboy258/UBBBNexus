#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/Processors/BBBFirstPersonProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/DomainData/Context/BBBCharacterCameraContext.h"
#include "BBBWork/UBBBNexus/Player/Camera/BBBPlayerCameraSystem.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

void FBBBFirstPersonProcessor::Update(FBBBCharacterCameraContext &Context)
{
    auto &CameraSystem = Context.Output;
    const float DeltaSeconds = Context.DeltaSeconds;
    auto &View = Context.Data.Camera.View;
    auto &Body = *CameraSystem.Character.Get();
    auto &Boom = *CameraSystem.Boom;
    auto &Camera = *CameraSystem.Camera;
    const auto *Movement = Body.GetCharacterMovement();
    const double Floor = Body.GetActorLocation().Z - Body.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const bool bOnGround = Movement->IsMovingOnGround();
    const double Rise = Floor - View.FloorZ;
    if (bOnGround && View.bGrounded && FMath::Abs(Rise) <= Movement->MaxStepHeight)
    {
        if (FMath::Abs(Rise) > 2.0)
        {
            View.StepOffset = FMath::Clamp(View.StepOffset - Rise, -24.0, 24.0);
        }
        View.StepOffset *= FMath::Exp(-16.0 * DeltaSeconds);
    }
    else
    {
        View.StepOffset = 0;
    }
    View.FloorZ = Floor;
    View.bGrounded = bOnGround;

    // 以脚底和站蹲姿态确定眼高 不继承动画头骨的旋转或步态起伏
    const double Scale = Body.GetCapsuleComponent()->GetShapeScale();
    const FRotator Yaw(0, Context.Rotation.Yaw, 0);
    const double Down = FMath::SmoothStep(20.0, 75.0, -FRotator::NormalizeAxis(Context.Rotation.Pitch));
    const FVector LocalEye(12.0 + 11.0 * Down, 0.0, FMath::Lerp(168.0, 110.0, double(Context.CrouchAlpha)));
    FVector Eye = FVector(Context.Location.X, Context.Location.Y, Floor + View.StepOffset)
        + Yaw.RotateVector(LocalEye * Scale);
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(BBBEyeClearance), false, &Body);
    Query.AddIgnoredActor(&CameraSystem);
    if (Body.GetWorld()->SweepSingleByChannel(Hit, Body.GetActorLocation(), Eye, FQuat::Identity,
        ECC_Camera, FCollisionShape::MakeSphere(10.0f), Query))
    {
        Eye = Hit.bStartPenetrating ? Body.GetActorLocation() : Hit.Location;
    }
    Boom.TargetArmLength = 0;
    Boom.TargetOffset = FVector::ZeroVector;
    Boom.SocketOffset = FVector::ZeroVector;
    Boom.bDoCollisionTest = false;
    Context.Rotation.Roll = 0;
    CameraSystem.SetActorLocationAndRotation(Eye, Context.Rotation);
    Camera.SetFieldOfView(CameraSystem.EyeFieldOfView);
    auto &Post = Camera.PostProcessSettings;
    Post.bOverride_MotionBlurAmount = true;
    Post.MotionBlurAmount = 0;
    Post.bOverride_DepthOfFieldEnabled = true;
    Post.DepthOfFieldEnabled = false;
    Post.bOverride_DepthOfFieldFocalDistance = false;
    Post.bOverride_DepthOfFieldDepthBlurRadius = false;
    if (CameraSystem.InnerOutlineInstance)
    {
        Post.RemoveBlendable(CameraSystem.InnerOutlineInstance.Get());
    }
}
