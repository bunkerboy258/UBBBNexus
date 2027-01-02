#include "BBBWork/UBBBNexus/Player/Camera/BBBPlayerCameraSystem.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

ABBBPlayerCameraSystem::ABBBPlayerCameraSystem()
{
    InnerOutlineMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(
        TEXT("/Game/_Project/Camera/Materials/M_LocalCharacterInnerOutline.M_LocalCharacterInnerOutline")));
    PrimaryActorTick.bCanEverTick = false;
    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    SetRootComponent(Boom);
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
    Boom->PrimaryComponentTick.TickGroup = TG_PostPhysics;
    Boom->PrimaryComponentTick.EndTickGroup = TG_PostPhysics;
}

ABBBPlayerCameraSystem *ABBBPlayerCameraSystem::Link(APlayerController &Player, ABBBCharacter &Target,
    TSubclassOf<ABBBPlayerCameraSystem> OutputClass)
{
    if (!ensureMsgf(OutputClass && Player.IsLocalController(), TEXT("本地观察需要相机蓝图和本地控制器")))
    {
        return nullptr;
    }
    FActorSpawnParameters Params;
    Params.Owner = &Player;
    auto *Output = Player.GetWorld()->SpawnActor<ABBBPlayerCameraSystem>(OutputClass, Target.GetActorTransform(), Params);
    if (Output)
    {
        Output->Initialize(Target, Player);
    }
    return Output;
}

void ABBBPlayerCameraSystem::Unlink()
{
    if (Controller.IsValid() && Controller->GetViewTarget() == this)
    {
        Controller->SetViewTarget(Controller.Get());
    }
    Destroy();
}

void ABBBPlayerCameraSystem::ResetAimDepth()
{
    AimDepthHistory.Reset();
}

FVector ABBBPlayerCameraSystem::ResolvePredictedViewLocation(const FRotator &Facing) const
{
    if (!Camera || !Boom)
    {
        return GetActorLocation();
    }

    if (Character.IsValid() && Character->RuntimeData.Camera.ReadCharacterViewState().Mode == EBBBCharacterCameraMode::FirstPerson)
    {
        const FVector Origin = Character->GetActorLocation();
        const FVector Offset = Camera->GetComponentLocation() - Origin;
        return Origin + Offset.RotateAngleAxis(Facing.Yaw - GetActorRotation().Yaw, FVector::UpVector);
    }
    const FVector PreviousPivot = GetActorLocation() + Boom->TargetOffset;
    const FVector LocalCameraOffset = GetActorQuat().UnrotateVector(
        Camera->GetComponentLocation() - PreviousPivot);
    FRotator PredictedRotation = Facing;
    PredictedRotation.Roll += RecoilOffset.Z;
    return PreviousPivot + PredictedRotation.Quaternion().RotateVector(LocalCameraOffset);
}

FVector ABBBPlayerCameraSystem::UpdateAimDepth(const FVector &Origin, const FVector &Direction, const FVector &HitWorld)
{
    const double HitDepth = FVector::DotProduct(HitWorld - Origin, Direction);
    if (!Direction.IsNormalized() || !FMath::IsFinite(HitDepth) || HitDepth < 0.0)
    {
        ResetAimDepth();
        return HitWorld;
    }

    // 贴墙时只延长姿势射线 避免双臂向枪口后方反折 实际命中仍由枪管遮挡和弹道决定
    const double BodyDepth = Character.IsValid()
        ? FVector::DotProduct(Character->GetActorLocation() - Origin, Direction) : 0.0;
    constexpr double MinPoseReachCm = 120.0;
    const double Depth = FMath::Max(HitDepth, BodyDepth + MinPoseReachCm);
    if (!AimDepthHistory.IsSet())
    {
        FAimDepthHistory &First = AimDepthHistory.Emplace();
        First.PreviousHitDepth = Depth;
        First.AcceptedDepth = Depth;
        First.PoseDepth = Depth;
        return Origin + Direction * Depth;
    }

    // 逆深度反映越肩视差 同样的距离变化在近景更明显
    const auto InverseDepth = [](double Distance) { return 1.0 / (1.0 + Distance); };
    constexpr double JumpThreshold = 1.0 / 1200.0;
    FAimDepthHistory &History = AimDepthHistory.GetValue();
    const double Now = GetWorld()->GetTimeSeconds();
    const double Change = InverseDepth(Depth) - InverseDepth(History.AcceptedDepth);
    if (FMath::Abs(Change) <= JumpThreshold)
    {
        History.CandidateSince.Reset();
        History.AcceptedDepth = Depth;
    }
    else
    {
        const double PreviousChange = InverseDepth(History.PreviousHitDepth) - InverseDepth(History.AcceptedDepth);
        if (!History.CandidateSince.IsSet() || PreviousChange * Change <= 0.0
            || FMath::Abs(Change - PreviousChange) > JumpThreshold)
        {
            History.CandidateSince = Now;
        }
        const double ConfirmAt = History.CandidateSince.GetValue() + FMath::Max(0.0f, DepthConfirmSeconds);
        if (Now >= ConfirmAt)
        {
            History.BlendStartDepth = History.PoseDepth;
            History.BlendSince = ConfirmAt;
            History.AcceptedDepth = Depth;
            History.CandidateSince.Reset();
        }
    }
    History.PreviousHitDepth = Depth;

    History.PoseDepth = History.AcceptedDepth;
    if (History.BlendSince.IsSet())
    {
        const double Elapsed = Now - History.BlendSince.GetValue();
        if (Elapsed < DepthBlendSeconds)
        {
            const double Alpha = FMath::SmoothStep(0.0, 1.0, Elapsed / DepthBlendSeconds);
            History.PoseDepth = 1.0 / FMath::Lerp(InverseDepth(History.BlendStartDepth),
                InverseDepth(History.AcceptedDepth), Alpha) - 1.0;
        }
        else
        {
            History.BlendSince.Reset();
        }
    }
    return Origin + Direction * FMath::Max(History.PoseDepth, BodyDepth + MinPoseReachCm);
}

void ABBBPlayerCameraSystem::Initialize(ABBBCharacter &InCharacter, APlayerController &InController)
{
    if (InnerOutlineInstance)
    {
        Camera->PostProcessSettings.RemoveBlendable(InnerOutlineInstance.Get());
        InnerOutlineInstance = nullptr;
    }
    const auto &Readability = InCharacter.GetCharacterConfig().Appearance;
    if (InController.IsLocalController())
    {
        // 游玩相机关闭画面四周的暗角
        Camera->PostProcessSettings.bOverride_VignetteIntensity = true;
        Camera->PostProcessSettings.VignetteIntensity = 0.0f;
        UMaterialInterface *Parent = InnerOutlineMaterial.LoadSynchronous();
        if (ensureMsgf(Parent, TEXT("本地角色内侧轮廓材质缺失")))
        {
            InnerOutlineInstance = UMaterialInstanceDynamic::Create(Parent, this);
            InnerOutlineInstance->SetScalarParameterValue(TEXT("MaskStencil"), FMath::Clamp(Readability.ReadabilityStencil, 1, 255));
            InnerOutlineInstance->SetScalarParameterValue(TEXT("OutlineWidth"), FMath::Clamp(Readability.InnerOutlineWidth, 0.0f, 2.0f));
            InnerOutlineInstance->SetScalarParameterValue(TEXT("OutlineOpacity"), FMath::Clamp(Readability.InnerOutlineOpacity, 0.0f, 1.0f));
            Camera->PostProcessSettings.AddBlendable(InnerOutlineInstance.Get(), 1.0f);
        }
    }
    Character = &InCharacter;
    Controller = &InController;
    ActiveRecoilSettings = DefaultRecoilSettings;
    LastCameraRevision = InCharacter.RuntimeData.Parse.ReadCameraState().ImpulseRevision;
    FBBBCharacterUpdatePipeline::RegisterCameraTicks(InCharacter, *Boom);
    ensureMsgf(FMath::IsFinite(HipArmLength) && HipArmLength > 0.0f
        && FMath::IsFinite(AimArmLength) && AimArmLength > 0.0f && AimArmLength < HipArmLength
        && FMath::IsFinite(HipFieldOfView) && HipFieldOfView >= 30.0f && HipFieldOfView <= 120.0f
        && FMath::IsFinite(AimFieldOfView) && AimFieldOfView >= 30.0f && AimFieldOfView < HipFieldOfView
        && FMath::IsFinite(HipShoulderOffset) && HipShoulderOffset >= 0.0f
        && FMath::IsFinite(AimShoulderOffset) && AimShoulderOffset >= 0.0f
        && FMath::IsFinite(HipPivotHeight) && FMath::IsFinite(AimPivotHeight)
        && FMath::IsFinite(AimCrouchPivotDrop) && AimCrouchPivotDrop >= 0.0f
        && FMath::IsFinite(AimBlendDuration) && AimBlendDuration > 0.0f
        && FMath::IsFinite(AimFocusDistance) && AimFocusDistance >= 100.0f
        && FMath::IsFinite(AimDepthOfFieldFStop) && AimDepthOfFieldFStop >= 1.0f && AimDepthOfFieldFStop <= 32.0f,
        TEXT("[BBBCamera]相机构图配置无效"));
    Boom->bDoCollisionTest = true;
    Camera->SetRelativeLocation(FVector::ZeroVector);
    AimBlendProgress = 0.0f;
    Boom->TargetArmLength = HipArmLength;
    Boom->TargetOffset.Z = HipPivotHeight;
    Boom->SocketOffset.Y = HipShoulderOffset;
    Camera->SetFieldOfView(HipFieldOfView);

    ensureMsgf(FMath::IsFinite(StanceHeightBlendDuration) && StanceHeightBlendDuration > 0.0f,
        TEXT("[BBBCamera]站蹲高度过渡时间必须为有限正数"));
    SmoothedCapsuleHalfHeight = InCharacter.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    CapsuleHeightBlendStart = SmoothedCapsuleHalfHeight;
    CapsuleHeightBlendTarget = SmoothedCapsuleHalfHeight;
    CapsuleHeightBlendElapsed = 0.0f;
    SetActorLocationAndRotation(InCharacter.GetActorLocation(), InController.GetControlRotation());
}

void ABBBPlayerCameraSystem::Submit(const FBBBPlayerCameraInput &Packet)
{
    if (ensureMsgf(IsInGameThread() && !Packet.Impulse.ContainsNaN(),
        TEXT("[BBBCamera]Invalid camera contribution")))
    {
        if (!Pending.IsSet())
        {
            Pending = FBBBPlayerCameraInput{};
        }
        Pending->Impulse += Packet.Impulse;
    }
}

void ABBBPlayerCameraSystem::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (InnerOutlineInstance)
    {
        Camera->PostProcessSettings.RemoveBlendable(InnerOutlineInstance.Get());
        InnerOutlineInstance = nullptr;
    }
    Super::EndPlay(EndPlayReason);
}
