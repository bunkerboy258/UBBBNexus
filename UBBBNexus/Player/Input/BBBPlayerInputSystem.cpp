#include "BBBWork/UBBBNexus/Player/Input/BBBPlayerInputSystem.h"

#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Aim/FBBBCharacterAimLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Animation/FBBBCharacterFireIntentLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Interaction/FBBBCharacterInteractionPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Interaction/FBBBCharacterInteractionSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Life/FBBBCharacterRescueBeginLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Life/FBBBCharacterRescueCancelLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Locomotion/FBBBCharacterMovementLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Locomotion/FBBBCrouchLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Locomotion/FBBBJumpLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Locomotion/FBBBRunLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassSubsystem.h"
#include "BBBWork/UBBBNexus/Player/BBBPlayerController.h"
#include "BBBWork/UBBBNexus/Player/Camera/BBBPlayerCameraSystem.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedPlayerInput.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputActionValue.h"
#include "Slate/SceneViewport.h"

namespace
{
    TAutoConsoleVariable<float> MouseSensitivity(TEXT("bbb.Input.MouseSensitivity"), 1.0f, TEXT("本地鼠标视角灵敏度倍率"));

    bool IsRunHeld(const APlayerController& Controller, const UInputAction* RunAction)
    {
        const UEnhancedPlayerInput* Input = Cast<UEnhancedPlayerInput>(Controller.PlayerInput);
        if (!RunAction || !Input)
        {
            return false;
        }
        if (Input->GetActionValue(RunAction).Get<bool>())
        {
            return true;
        }

        // 视口清空输入后 仍按住的 Shift 可能不会再次触发 只恢复当前映射中的奔跑键
        const UWorld* World = Controller.GetWorld();
        const UGameViewportClient* ViewportClient = World ? World->GetGameViewport() : nullptr;
        const FSceneViewport* Viewport = ViewportClient ? ViewportClient->GetGameViewport() : nullptr;
        if (!Viewport || !Viewport->HasFocus() || !FSlateApplication::IsInitialized())
        {
            return false;
        }
        const FSlateApplication& Slate = FSlateApplication::Get();
        if (!Slate.IsActive())
        {
            return false;
        }

        const FModifierKeysState Modifiers = Slate.GetModifierKeys();
        if (!Modifiers.IsShiftDown())
        {
            return false;
        }
        for (const FEnhancedActionKeyMapping& Mapping : Input->GetEnhancedActionMappingsView())
        {
            if (Mapping.Action == RunAction && ((Mapping.Key == EKeys::LeftShift && Modifiers.IsLeftShiftDown())
                || (Mapping.Key == EKeys::RightShift && Modifiers.IsRightShiftDown())))
            {
                return true;
            }
        }
        return false;
    }
}

UBBBPlayerInputSystem::UBBBPlayerInputSystem()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UBBBPlayerInputSystem::Bind(UEnhancedInputComponent &Input)
{
    if (!ensureMsgf(Config.MoveAction && Config.LookAction,
        TEXT("[BBBInput]Configure input actions on the player input component")))
    {
        return;
    }

    Input.BindAction(Config.MoveAction, ETriggerEvent::Triggered, this, &ThisClass::OnMove);
    Input.BindAction(Config.LookAction, ETriggerEvent::Triggered, this, &ThisClass::OnLook);
    for (const ETriggerEvent Event : {ETriggerEvent::Completed, ETriggerEvent::Canceled})
    {
        Input.BindAction(Config.MoveAction, Event, this, &ThisClass::StopMoving);
    }

    // 按住型动作在正常松开和输入被取消时都要释放
    const auto BindHold = [this, &Input](const UInputAction *Action, auto Handler)
    {
        if (!Action)
        {
            return;
        }
        Input.BindAction(Action, ETriggerEvent::Started, this, Handler, true);
        Input.BindAction(Action, ETriggerEvent::Completed, this, Handler, false);
        Input.BindAction(Action, ETriggerEvent::Canceled, this, Handler, false);
    };

    BindHold(Config.FireAction, &ThisClass::OnFire);
    BindHold(Config.PrecisionAimAction, &ThisClass::OnAim);
    BindHold(Config.CrouchAction, &ThisClass::SubmitCrouch);
    BindHold(Config.RescueAction, &ThisClass::SubmitRescue);

    // 单次动作只在按下时触发
    if (Config.JumpAction)
    {
        Input.BindAction(Config.JumpAction, ETriggerEvent::Started, this, &ThisClass::QueueJump);
    }
    if (Config.ReloadAction)
    {
        Input.BindAction(Config.ReloadAction, ETriggerEvent::Started, this, &ThisClass::SubmitReload);
    }

    for (int32 Slot = 0; Slot < Config.ItemSlotActions.Num(); ++Slot)
    {
        if (!ensureMsgf(Config.ItemSlotActions[Slot], TEXT("[BBBInput]快捷槽位动作缺失 Slot=%d"), Slot))
        {
            continue;
        }
        Input.BindAction(Config.ItemSlotActions[Slot], ETriggerEvent::Started, this, &ThisClass::SubmitItemSlot, Slot);
    }
}

void UBBBPlayerInputSystem::TickComponent(const float DeltaTime, const ELevelTick TickType,
    FActorComponentTickFunction *ThisTickFunction)
{
    if (Character.IsValid() && Character->RuntimeData.Interaction.ReadInteractionUseState().bBusy)
    {
        bFire = false;
        FirePressCount = 0;
        bAim = false;
    }

    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    APlayerController *Controller = Cast<APlayerController>(GetOwner());
    if (!Controller || !Controller->IsLocalController())
    {
        return;
    }

    SetCharacter(Cast<ABBBCharacter>(Controller->GetPawn()));
    if (!Character.IsValid())
    {
        return;
    }

    const FRotator Facing = UpdateView(*Controller);
    SubmitMovement(Facing);
    SubmitRun(bInputEnabled && IsRunHeld(*Controller, Config.RunAction));
    SubmitAim(*Controller, Facing.Vector());
    SubmitActions();
}

void UBBBPlayerInputSystem::SetCharacter(ABBBCharacter *Target)
{
    APlayerController *Controller = Cast<APlayerController>(GetOwner());
    const bool bValidLocalTarget = !Target
        || (Controller
            && Controller->IsLocalController()
            && Controller->GetPawn() == Target
            && Target->IsLocallyControlled());

    if (!ensureMsgf(bValidLocalTarget,
        TEXT("[BBBInput]Player input rejected a character that is not the local controller pawn")))
    {
        Target = nullptr;
    }

    if (Character.Get() == Target && (Target || !Camera))
    {
        return;
    }

    if (ABBBCharacter *Previous = Character.Get())
    {
        // 解绑时释放持续输入 保留最后朝向避免无输入帧将角色转向世界零度
        FBBBCharacterMovementLocalControlPacket ReleasedControl;
        ReleasedControl.FacingWorld = Previous->GetActorRotation();
        Previous->SubmitInput(ReleasedControl);
        Previous->SubmitInput(FBBBCharacterFireIntentLocalControlPacket{false});
        ReleaseHeldInputs();
        Previous->RemoveTickPrerequisiteComponent(this);
    }

    DestroyPlayerCamera(Controller);
    Character = Target;
    ResetInput();

    if (!Target)
    {
        return;
    }

    // 控制器先采样输入 适配层再提交数据 角色随后更新
    AddTickPrerequisiteActor(Controller);
    Target->AddTickPrerequisiteComponent(this);
    CreatePlayerCamera(*Controller, *Target);
}

void UBBBPlayerInputSystem::SetInputEnabled(const bool bEnabled)
{
    bInputEnabled = bEnabled;
    if (bEnabled)
    {
        return;
    }

    if (IsValid(Camera))
    {
        Camera->ResetAimDepth();
    }
    ReleaseHeldInputs();
    ResetInput();
}

void UBBBPlayerInputSystem::ReleaseHeldInputs()
{
    SubmitRescue(false);
    SubmitRun(false);
    SubmitCrouch(false);
}

void UBBBPlayerInputSystem::ResetInput()
{
    MoveAxis = FVector2D::ZeroVector;
    LookAxis = FVector2D::ZeroVector;
    bAim = false;
    bFire = false;
    FirePressCount = 0;
    bJump = false;
}

void UBBBPlayerInputSystem::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    SetCharacter(nullptr);
    Super::EndPlay(EndPlayReason);
}

void UBBBPlayerInputSystem::OnMove(const FInputActionValue &Value)
{
    if (bInputEnabled)
    {
        MoveAxis = Value.Get<FVector2D>();
    }
}

void UBBBPlayerInputSystem::StopMoving()
{
    MoveAxis = FVector2D::ZeroVector;
}

void UBBBPlayerInputSystem::OnLook(const FInputActionValue &Value)
{
    if (bInputEnabled)
    {
        LookAxis += Value.Get<FVector2D>();
    }
}

bool UBBBPlayerInputSystem::CanStartInteraction() const
{
    return bInputEnabled && Character.IsValid()
        && !Character->RuntimeData.Interaction.ReadInteractionUseState().bBusy;
}

void UBBBPlayerInputSystem::OnFire(const bool bHeld)
{
    bFire = bHeld && CanStartInteraction();
    if (bFire)
    {
        ++FirePressCount;
    }
}

void UBBBPlayerInputSystem::OnAim(const bool bHeld)
{
    bAim = bHeld && CanStartInteraction();
}

void UBBBPlayerInputSystem::QueueJump()
{
    bJump = bInputEnabled;
}

void UBBBPlayerInputSystem::SubmitRescue(const bool bHeld)
{
    if (!Character.IsValid())
    {
        return;
    }

    if (!bHeld)
    {
        Character->SubmitInput(FBBBCharacterRescueCancelLocalControlPacket{});
    }
    else if (bInputEnabled)
    {
        Character->SubmitInput(FBBBCharacterRescueBeginLocalControlPacket{});
    }
}

void UBBBPlayerInputSystem::SubmitItemSlot(const int32 Slot)
{
    if (!bInputEnabled || !Character.IsValid())
    {
        return;
    }
    if (Slot < 0 || Slot >= Character->RuntimeData.Item.ReadCharacterItemBarState().QuickAccessSlotCount)
    {
        return;
    }
    if (ABBBPlayerController *Controller = Cast<ABBBPlayerController>(GetOwner()))
    {
        Controller->SubmitItemSelect(Slot);
    }
}

void UBBBPlayerInputSystem::SubmitReload()
{
    if (!bInputEnabled || !Character.IsValid())
    {
        return;
    }
    Character->SubmitInput(FBBBCharacterInteractionSecondaryLocalControlPacket{});
}

void UBBBPlayerInputSystem::SubmitRun(const bool bRun)
{
    if (ABBBCharacter *Target = Character.Get())
    {
        Target->SubmitInput(FBBBRunLocalControlPacket{bRun && bInputEnabled});
    }
}

void UBBBPlayerInputSystem::SubmitCrouch(const bool bCrouch)
{
    if (ABBBCharacter *Target = Character.Get())
    {
        Target->SubmitInput(FBBBCrouchLocalControlPacket{bCrouch && bInputEnabled});
    }
}

FRotator UBBBPlayerInputSystem::UpdateView(APlayerController &Controller)
{
    // 只接管默认控制器或角色的视角 正在播放或混合的演出镜头等发起者交还
    AActor *CurrentView = Controller.GetViewTarget();
    if (IsValid(Camera) && (!CurrentView || CurrentView == &Controller || CurrentView == Character.Get())
        && Controller.PlayerCameraManager && !Controller.PlayerCameraManager->PendingViewTarget.Target)
    {
        Camera->ResetAimDepth();
        Controller.SetViewTarget(Camera);
    }

    FRotator Facing = Controller.GetControlRotation();
    const float TurnRate = BaseTurnRate * MouseSensitivity.GetValueOnGameThread();
    Facing.Yaw += LookAxis.X * TurnRate;
    Facing.Pitch = FMath::ClampAngle(Facing.Pitch + LookAxis.Y * TurnRate, -89.0f, 89.0f);
    Controller.SetControlRotation(Facing);
    LookAxis = FVector2D::ZeroVector;
    return Facing;
}

void UBBBPlayerInputSystem::SubmitMovement(const FRotator &Facing)
{
    FBBBCharacterMovementLocalControlPacket Movement;
    const FVector2D Axis = MoveAxis.Size() > Config.MoveDeadZone ? MoveAxis : FVector2D::ZeroVector;
    const FRotator Yaw(0.0f, Facing.Yaw, 0.0f);
    Movement.MoveWorld = (Yaw.Vector() * Axis.Y
        + FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y) * Axis.X).GetClampedToMaxSize(1.0f);
    Movement.FacingWorld = Facing;
    Character->SubmitInput(Movement);
}

void UBBBPlayerInputSystem::SubmitAim(APlayerController &Controller, const FVector &ViewDirection)
{
    FVector ViewLocation;
    FRotator ViewRotation;
    Controller.GetPlayerViewPoint(ViewLocation, ViewRotation);

    FBBBCharacterAimLocalControlPacket Aim;
    Aim.bAim = bAim;
    Aim.AimTargetWorld = ResolveAimTargetWorld(ViewLocation, ViewDirection);
    if (bInputEnabled && IsValid(Camera))
    {
        Aim.PoseAimTargetWorld = Camera->UpdateAimDepth(ViewLocation, ViewDirection, Aim.AimTargetWorld);
    }
    Character->SubmitInput(Aim);
}

void UBBBPlayerInputSystem::SubmitActions()
{
    Character->SubmitInput(FBBBCharacterFireIntentLocalControlPacket{bFire});

    // 主行为同时保留连续按住与采样间隔中的独立点击
    if (bFire || FirePressCount > 0)
    {
        Character->SubmitInput(FBBBCharacterInteractionPrimaryLocalControlPacket{FirePressCount});
    }
    FirePressCount = 0;

    // 切换角色或禁用输入会先清除待提交的跳跃. 提交后清除标记 防止下一帧重复提交.
    if (bJump)
    {
        Character->SubmitInput(FBBBJumpLocalControlPacket{});
    }
    bJump = false;
}

void UBBBPlayerInputSystem::DestroyPlayerCamera(APlayerController *Controller)
{
    if (!Camera)
    {
        return;
    }

    if (Controller && Controller->GetViewTarget() == Camera)
    {
        Controller->SetViewTarget(Controller);
    }
    Camera->Destroy();
    Camera = nullptr;
}

void UBBBPlayerInputSystem::CreatePlayerCamera(APlayerController &Controller, ABBBCharacter &Target)
{
    if (!ensureMsgf(CameraClass, TEXT("[BBBInput]玩家输入组件未配置相机蓝图类")))
    {
        return;
    }
    FActorSpawnParameters Parameters;
    Parameters.Owner = &Controller;
    Camera = GetWorld()->SpawnActor<ABBBPlayerCameraSystem>(
        CameraClass, Target.GetActorTransform(), Parameters);
    if (ensureMsgf(Camera, TEXT("[BBBInput]Camera creation failed")))
    {
        Camera->Initialize(Target, Controller);
    }
}

FVector UBBBPlayerInputSystem::ResolveAimTargetWorld(const FVector& ViewLocation, const FVector& ViewDirection) const
{
    const FVector Direction = ViewDirection.GetSafeNormal();
    const float Distance = FMath::IsFinite(AimTargetDistance) ? FMath::Clamp(AimTargetDistance, 1.0f, 10000.0f) : 10000.0f;
    const FVector End = ViewLocation + Direction * Distance;
    UWorld* World = GetWorld();
    if (!World || Direction.IsNearlyZero())
    {
        return End;
    }

    FVector Start = ViewLocation;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBPlayerAimTarget), true);
    Params.AddIgnoredActor(GetOwner());
    Params.AddIgnoredActor(Camera);
    if (ABBBCharacter* Target = Character.Get())
    {
        Params.AddIgnoredActor(Target);
        Params.AddIgnoredActor(Target->GetHeldItem());
        // 第三人称相机后退段不生成角色身后的瞄准目标
        const double ForwardDistance = FMath::Clamp(
            FVector::DotProduct(Target->GetActorLocation() - ViewLocation, Direction), 0.0, Distance - 1.0);
        Start += Direction * ForwardDistance;
    }

    FHitResult WorldHit;
    const bool bWorldHit = World->LineTraceSingleByChannel(WorldHit, Start, End, ECC_Visibility, Params);
    FVector AimTarget = bWorldHit ? WorldHit.ImpactPoint : End;
    if (UBBBMassSubsystem* Mass = World->GetSubsystem<UBBBMassSubsystem>())
    {
        FMassEntityHandle HitEntity;
        float HitTime = 1.0f;
        FVector HitPosition;
        FVector HitNormal;
        EPhysicalSurface HitSurface;
        uint8 HitPart = 0;
        // 场景遮挡已裁短查询范围 不扫描墙后的实体
        if (Mass->TraceEntities(Start, AimTarget, 0.0f, {}, HitEntity, HitTime, HitPosition, HitNormal, HitSurface, HitPart))
        {
            AimTarget = HitPosition;
        }
    }

    // 只向角色提交当前目标 枪口姿态负责收敛 子弹仍从实际枪口正前方发射
    return AimTarget;
}
