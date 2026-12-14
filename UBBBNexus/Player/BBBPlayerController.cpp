#include "BBBWork/UBBBNexus/Player/BBBPlayerController.h"
#include "Test/V01/Gameplay/BBBV01SceneReadinessProcessor.h"
#include "Test/V01/Gameplay/BBBV01TutorialSubsystem.h"
#include "Online/BBBOnlineSubsystem.h"
#include "BBBWork/UBBBNexus/Player/BBBPlayerExplorationSystem.h"
#include "Engine/LocalPlayer.h"
#include "Camera/PlayerCameraManager.h"
#include "TimerManager.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Interaction/FBBBCharacterQuickMeleeLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Base/BBBConsumable.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Base/Config/BBBConsumableDefinition.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Interaction/FBBBCharacterInteractionFinishLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Item/FBBBCharacterItemQuickUseLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Interaction/FBBBCharacterInteractionPrimaryLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Player/BBBPlayerItemDisplayData.h"
#include "BBBWork/UBBBNexus/Player/Input/BBBPlayerInputSystem.h"
#include "BBBWork/UBBBNexus/Player/UI/BBBPlayerItemView.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Appearance/FBBBCharacterAppearanceBaseLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Item/FBBBCharacterItemAddLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Item/FBBBCharacterItemMoveLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Item/FBBBCharacterItemSelectLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentDefinition.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "UObject/ConstructorHelpers.h"
DEFINE_LOG_CATEGORY_STATIC(LogBBBPlayerController, Log, All);

ABBBPlayerController::ABBBPlayerController()
{
    bReplicates = true;
    // 视角由本地输入系统接管 避免联网接管角色时相机自动切回角色
    bAutoManageActiveCameraTarget = false;
    PlayerInputSystem = CreateDefaultSubobject<UBBBPlayerInputSystem>(TEXT("PlayerInputSystem"));
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultMappingContextAsset(TEXT("/Game/_Project/Input/IMC_Default.IMC_Default"));
    if (DefaultMappingContextAsset.Succeeded())
    {
        DefaultMappingContext = DefaultMappingContextAsset.Object;
    }
}

void ABBBPlayerController::SpawnPlayerCameraManager()
{
    Super::SpawnPlayerCameraManager();
    if (PlayerCameraManager)
    {
        PlayerCameraManager->bClientSimulatingViewTarget = true;
    }
}

void ABBBPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::G, IE_Pressed, this, &ABBBPlayerController::QuickUse);
    InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ABBBPlayerController::QuickMelee);

    InputComponent->BindKey(EKeys::B, IE_Pressed, this, &ABBBPlayerController::ToggleBackpack);
    InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ABBBPlayerController::CycleQuickThrowable);

    // 每个运行时控制器独立创建菜单动作 避免构造阶段对象被蓝图默认值覆盖
    ToggleMouseAction = NewObject<UInputAction>(this, TEXT("IA_ToggleMouse"));
    if (ToggleMouseAction)
    {
        ToggleMouseAction->ValueType = EInputActionValueType::Boolean;
    }
    ToggleMouseIMC = NewObject<UInputMappingContext>(this, TEXT("IMC_ToggleMouse"));
    if (ToggleMouseIMC && ToggleMouseAction)
    {
        ToggleMouseIMC->MapKey(ToggleMouseAction, EKeys::Escape);
    }

    UEnhancedInputComponent *EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
    if (!ensureMsgf(EnhancedInput && PlayerInputSystem,
        TEXT("[BBBInput]增强输入组件或玩家输入组件缺失")))
    {
        return;
    }
    PlayerInputSystem->Bind(*EnhancedInput);
    UE_LOG(LogBBBPlayerController, Log,
        TEXT("[BBBInput]输入绑定完成 Controller=%s Bindings=%d ToggleMouseAction=%s"),
        *GetName(), EnhancedInput->GetActionEventBindings().Num(), *GetNameSafe(ToggleMouseAction));

    // 鼠标菜单动作缺失不能阻断角色移动与视角输入
    if (!ensureMsgf(ToggleMouseAction && ToggleMouseIMC, TEXT("[BBBInput]鼠标切换动作或映射缺失")))
    {
        return;
    }

    EnhancedInput->BindAction(ToggleMouseAction, ETriggerEvent::Started, this, &ABBBPlayerController::ToggleMouseCursor);
}

void ABBBPlayerController::BeginPlay()
{
    Super::BeginPlay();
    // 每个控制器都可能收到 BeginPlay 只有本地玩家需要界面和输入映射
    if (!IsLocalController())
    {
        return;
    }
    ULocalPlayer *LocalPlayer = GetLocalPlayer();
    if (!LocalPlayer)
    {
        return;
    }
    ItemView = CreateWidget<UBBBPlayerItemView>(this, UBBBPlayerItemView::StaticClass());
    if (ensureMsgf(ItemView, TEXT("[BBBItems]玩家物品界面创建失败")))
    {
        ItemView->AddToPlayerScreen();
    }
    UEnhancedInputLocalPlayerSubsystem *Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
    if (!Subsystem)
    {
        return;
    }
    if (DefaultMappingContext)
    {
        Subsystem->AddMappingContext(DefaultMappingContext, MappingContextPriority);
    }
    // 菜单映射比默认映射高一级 避免 Escape 被普通操作占用
    if (ToggleMouseIMC)
    {
        Subsystem->AddMappingContext(ToggleMouseIMC, MappingContextPriority + 1);
    }
    SetMouseMenuMode(false);
}

void ABBBPlayerController::ToggleMouseCursor()
{
    if (!IsLocalController())
    {
        return;
    }
    if (const UWorld* World = GetWorld())
    {
        if (World->GetTimeSeconds() < GameplayMouseLockUntil)
        {
            return;
        }
    }
    if (IsBackpackOpen())
    {
        ToggleBackpack();
        return;
    }
    // 关闭背包的这一帧不要再拿同一次按键切换鼠标模式
    if (bGameplayPresentationSuppressed || GFrameCounter == BackpackClosedFrame)
    {
        return;
    }
    SetMouseMenuMode(!bShowMouseCursor);
}

void ABBBPlayerController::CycleQuickThrowable()
{
    auto* ItemCharacter = GetItemCharacter();
    if (!ItemCharacter || IsPlayerMenuOpen() || bShowMouseCursor || !PlayerInputSystem->IsInputEnabled())
    {
        return;
    }

    const auto& Inventory = ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState();
    const auto& Bar = ItemCharacter->RuntimeData.Item.ReadCharacterItemBarState();
    const int32 Count = Inventory.ConsumableQuickAccessSlotCount;
    const int32 Start = Inventory.EquipmentSlotCount + Inventory.WearableSlotCount;
    const int32 Selected = FMath::Clamp(Bar.SelectedThrowableSlot, INDEX_NONE, Count - 1);
    for (int32 Step = 1; Step <= Count; ++Step)
    {
        const int32 Slot = Start + (Selected + Step) % Count;
        if (!Inventory.Slots.IsValidIndex(Slot))
        {
            continue;
        }
        const auto& Item = Inventory.Slots[Slot];
        const auto* Definition = Cast<UBBBConsumableDefinition>(Item.Definition);
        if (Definition && Definition->bThrowable && Item.Quantity > 0)
        {
            ItemCharacter->SubmitInput(FBBBCharacterItemSelectLocalControlPacket{{Slot}});
            return;
        }
    }
}

bool ABBBPlayerController::IsBackpackOpen() const
{
    return ItemView && ItemView->IsBackpackOpen();
}

bool ABBBPlayerController::IsPlayerMenuOpen() const
{
    return IsBackpackOpen();
}

void ABBBPlayerController::ToggleBackpack()
{
    if (!IsLocalController() || !ItemView)
    {
        return;
    }
    if (IsBackpackOpen())
    {
        ItemView->SetBackpackOpen(false);
        BackpackClosedFrame = GFrameCounter;
        if (const UWorld* World = GetWorld())
        {
            GameplayMouseLockUntil = World->GetTimeSeconds() + 0.75;
        }
        SetMouseMenuMode(false);
        return;
    }
    if (GFrameCounter == BackpackClosedFrame)
    {
        return;
    }
    if (!HasItemInventory())
    {
        UE_LOG(LogBBBPlayerController, Warning, TEXT("[BBBItems]当前无法打开背包 Controller=%s"), *GetName());
        return;
    }
    ItemView->SetBackpackOpen(true);
    SetMouseMenuMode(true);
    ItemView->SetKeyboardFocus();
}

void ABBBPlayerController::ClientPlayThrowableFlash_Implementation(float Strength, float HoldSeconds, float TotalSeconds)
{
    if (!PlayerCameraManager || Strength <= 0.0f || TotalSeconds <= 0.0f)
    {
        return;
    }
    GetWorldTimerManager().ClearTimer(ThrowableFlashHold);
    if (HoldSeconds <= 0.0f)
    {
        PlayerCameraManager->StartCameraFade(Strength, 0.0f, TotalSeconds, FLinearColor::White, false);
        return;
    }
    PlayerCameraManager->StartCameraFade(Strength, Strength, HoldSeconds, FLinearColor::White, false, true);
    const auto Fade = FTimerDelegate::CreateWeakLambda(this, [this, Strength, HoldSeconds, TotalSeconds]()
    {
        if (PlayerCameraManager)
        {
            PlayerCameraManager->StartCameraFade(Strength, 0.0f, TotalSeconds - HoldSeconds, FLinearColor::White, false);
        }
    });
    GetWorldTimerManager().SetTimer(ThrowableFlashHold, Fade, HoldSeconds, false);
}

void ABBBPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    GetWorldTimerManager().ClearTimer(ThrowableFlashHold);
    if (ItemView)
    {
        ItemView->RemoveFromParent();
        ItemView = nullptr;
    }
    Super::EndPlay(EndPlayReason);
}

AActor *ABBBPlayerController::GetActiveItem() const
{
    const ABBBCharacter *ItemCharacter = GetItemCharacter();
    return ItemCharacter ? ItemCharacter->GetHeldItem() : nullptr;
}

void ABBBPlayerController::SetMouseMenuMode(bool bEnabled)
{
    PlayerInputSystem->SetInputEnabled(!bEnabled);
    // 菜单还要接收鼠标事件 角色的移动和视角输入已经单独停掉
    if (bEnabled)
    {
        FInputModeGameAndUI InputMode;
        InputMode.SetHideCursorDuringCapture(false);
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        if (auto* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
        {
            Viewport->SetMouseCaptureMode(EMouseCaptureMode::NoCapture);
            Viewport->SetMouseLockMode(EMouseLockMode::DoNotLock);
        }
        SetInputMode(InputMode);
        bShowMouseCursor = true;
        return;
    }
    if (FSlateApplication::IsInitialized())
    {
        FSlateApplication::Get().ReleaseAllPointerCapture();
    }
    bShowMouseCursor = false;
    FInputModeGameOnly InputMode;
    SetInputMode(InputMode);
    bShowMouseCursor = false;
    if (auto* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
    {
        Viewport->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently);
        Viewport->SetMouseLockMode(EMouseLockMode::LockOnCapture);
    }
    if (FSlateApplication::IsInitialized())
    {
        // PIE 中只有鼠标原因的焦点才会重新捕获光标
        FSlateApplication::Get().SetAllUserFocusToGameViewport(EFocusCause::Mouse);
    }
}

void ABBBPlayerController::SetFrontendInputCaptured(bool bCaptured)
{
    if (!IsLocalController())
    {
        return;
    }
    if (bCaptured)
    {
        GameplayMouseLockUntil = 0.0;
        if (IsBackpackOpen())
        {
            ItemView->SetBackpackOpen(false);
        }
    }
    SetMouseMenuMode(bCaptured);
}

void ABBBPlayerController::SetGameplayPresentationSuppressed(bool bSuppressed)
{
    if (!IsLocalController() || !ItemView || bGameplayPresentationSuppressed == bSuppressed)
    {
        return;
    }
    bGameplayPresentationSuppressed = bSuppressed;
    if (bSuppressed && IsBackpackOpen())
    {
        ToggleBackpack();
    }
    ItemView->SetVisibility(bSuppressed ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
}

ABBBCharacter *ABBBPlayerController::GetItemCharacter() const
{
    ABBBCharacter *ItemCharacter = Cast<ABBBCharacter>(GetPawn());
    if (!IsLocalController() || !IsValid(ItemCharacter) || !ItemCharacter->IsLocallyControlled())
    {
        return nullptr;
    }
    return ItemCharacter;
}

bool ABBBPlayerController::HasItemInventory() const
{
    const ABBBCharacter *ItemCharacter = GetItemCharacter();
    if (!ItemCharacter)
    {
        return false;
    }
    const auto &Inventory = ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState();
    return Inventory.BackpackSlotCount > 0 && Inventory.Slots.Num() >= Inventory.BackpackSlotCount;
}

int32 ABBBPlayerController::GetItemSlotCount() const
{
    const ABBBCharacter *ItemCharacter = GetItemCharacter();
    return ItemCharacter ? ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState().Slots.Num() : 0;
}

void ABBBPlayerController::GetStorageRange(EBBBItemType Type, int32 &Start, int32 &Count) const
{
    Start = 0;
    Count = 0;
    const auto *ItemCharacter = GetItemCharacter();
    if (!ItemCharacter)
    {
        return;
    }
    const auto &Inventory = ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState();
    if (Type == EBBBItemType::Equipment)
    {
        Start = Inventory.QuickAccessSlotCount;
        Count = Inventory.EquipmentSlotCount - Start;
    }
    if (Type == EBBBItemType::Wearable)
    {
        Start = Inventory.EquipmentSlotCount;
        Count = Inventory.WearableSlotCount;
    }
    if (Type == EBBBItemType::Consumable)
    {
        Start = Inventory.EquipmentSlotCount + Inventory.WearableSlotCount + Inventory.ConsumableQuickAccessSlotCount;
        Count = Inventory.ConsumableSlotCount - Inventory.ConsumableQuickAccessSlotCount;
    }
    if (Type == EBBBItemType::Misc)
    {
        Start = Inventory.EquipmentSlotCount + Inventory.WearableSlotCount + Inventory.ConsumableSlotCount;
        Count = Inventory.MiscSlotCount;
    }
}

void ABBBPlayerController::GetConsumableQuickRange(int32 &Start, int32 &Count) const
{
    Start = 0;
    Count = 0;
    if (const auto *ItemCharacter = GetItemCharacter())
    {
        const auto &Inventory = ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState();
        Start = Inventory.EquipmentSlotCount + Inventory.WearableSlotCount;
        Count = Inventory.ConsumableQuickAccessSlotCount;
    }
}

int32 ABBBPlayerController::GetSelectedConsumableSlot() const
{
    const auto *ItemCharacter = GetItemCharacter();
    return ItemCharacter ? ItemCharacter->RuntimeData.Item.ReadCharacterItemBarState().SelectedConsumableSlot : 0;
}

int32 ABBBPlayerController::GetSelectedThrowableSlot() const
{
    const auto* ItemCharacter = GetItemCharacter();
    if (!ItemCharacter)
    {
        return INDEX_NONE;
    }
    const auto& Inventory = ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState();
    const int32 Selected = ItemCharacter->RuntimeData.Item.ReadCharacterItemBarState().SelectedThrowableSlot;
    const int32 Slot = Inventory.EquipmentSlotCount + Inventory.WearableSlotCount + Selected;
    if (Selected < 0 || Selected >= Inventory.ConsumableQuickAccessSlotCount || !Inventory.Slots.IsValidIndex(Slot))
    {
        return INDEX_NONE;
    }
    const auto& Item = Inventory.Slots[Slot];
    const auto* Definition = Cast<UBBBConsumableDefinition>(Item.Definition);
    return Definition && Definition->bThrowable && Item.Quantity > 0 ? Selected : INDEX_NONE;
}

void ABBBPlayerController::GetWearSlotRange(int32 &Start, TArray<FName> &Names) const
{
    const ABBBCharacter *ItemCharacter = GetItemCharacter();
    Start = ItemCharacter ? ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState().BackpackSlotCount : 0;
    Names = ItemCharacter ? ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState().WearSlots : TArray<FName>();
}

UBBBItemDefinition *ABBBPlayerController::GetItemDefinition(const int32 Slot) const
{
    const ABBBCharacter *ItemCharacter = GetItemCharacter();
    if (!ItemCharacter)
    {
        return nullptr;
    }
    const auto &Inventory = ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState();
    return Inventory.Slots.IsValidIndex(Slot) ? Inventory.Slots[Slot].Definition.Get() : nullptr;
}

FGuid ABBBPlayerController::GetItemInstanceId(const int32 Slot) const
{
    const ABBBCharacter *ItemCharacter = GetItemCharacter();
    if (!ItemCharacter)
    {
        return FGuid();
    }
    const auto &Inventory = ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState();
    return Inventory.Slots.IsValidIndex(Slot) ? Inventory.Slots[Slot].InstanceId : FGuid();
}

int32 ABBBPlayerController::GetQuickAccessSlotCount() const
{
    const ABBBCharacter *ItemCharacter = GetItemCharacter();
    return ItemCharacter ? ItemCharacter->RuntimeData.Item.ReadCharacterItemBarState().QuickAccessSlotCount : 0;
}

FBBBPlayerItemDisplayData ABBBPlayerController::GetItemDisplayData(const int32 Slot) const
{
    FBBBPlayerItemDisplayData Data;
    const ABBBCharacter *ItemCharacter = GetItemCharacter();
    if (!ItemCharacter)
    {
        return Data;
    }
    const auto &Inventory = ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState();
    if (!Inventory.Slots.IsValidIndex(Slot))
    {
        return Data;
    }
    const auto &Item = Inventory.Slots[Slot];
    Data.InstanceId = Item.InstanceId;
    Data.Quantity = Item.Quantity;
    Data.bOccupied = IsValid(Item.Definition) && Item.InstanceId.IsValid() && Item.Quantity > 0;
    const int32 ConsumableStart = Inventory.EquipmentSlotCount + Inventory.WearableSlotCount;
    const bool bConsumableQuick = Slot >= ConsumableStart && Slot < ConsumableStart + Inventory.ConsumableQuickAccessSlotCount;
    Data.bQuick = (Slot >= 0 && Slot < GetQuickAccessSlotCount()) || bConsumableQuick;
    Data.QuickIndex = Data.bQuick ? (bConsumableQuick ? Slot - ConsumableStart : Slot) : INDEX_NONE;
    Data.bSelected = Slot == GetSelectedItemSlot();
    Data.bActive = Data.bOccupied && Item.HeldInstance && Item.HeldInstance == GetActiveItem();
    if (const UBBBItemDefinition *Definition = Item.Definition)
    {
        Data.bShowQuantity = Definition->MaxStack > 1;
        Data.Name = Definition->DisplayName.IsEmpty()
            ? FText::FromName(Definition->ItemId) : Definition->DisplayName;
        Data.Description = Definition->Description;
        Data.Icon = Definition->Icon;
        Data.DisplayImage = Definition->DisplayImage;
        Data.DisplayMaterial = Definition->DisplayMaterial;
        Data.PropertyIcon = Definition->PropertyIcon;
        if (Definition->ItemType == EBBBItemType::Equipment)
        {
            Data.EquipSlot = FBBBCharacterItemMoveLocalControlPacket::FirstEmptyWeaponQuickSlot;
        }
        if (Definition->ItemType == EBBBItemType::Consumable)
        {
            Data.EquipSlot = ConsumableStart;
        }
        if (Definition->ItemType == EBBBItemType::Wearable && !Definition->WearSlot.IsNone())
        {
            const int32 Position = Inventory.WearSlots.IndexOfByKey(Definition->WearSlot);
            if (Position != INDEX_NONE)
            {
                Data.EquipSlot = Inventory.BackpackSlotCount + Position;
            }
        }
    }
    return Data;
}

FText ABBBPlayerController::GetActiveItemName() const
{
    const auto *ItemCharacter = GetItemCharacter();
    const UBBBItemDefinition *Definition = ItemCharacter ? ItemCharacter->GetHeldItemDefinition() : nullptr;
    return Definition ? (Definition->DisplayName.IsEmpty()
        ? FText::FromName(Definition->ItemId) : Definition->DisplayName) : FText::GetEmpty();
}

int32 ABBBPlayerController::GetSelectedItemSlot() const
{
    const ABBBCharacter *ItemCharacter = GetItemCharacter();
    return ItemCharacter ? ItemCharacter->RuntimeData.Item.ReadCharacterItemBarState().SelectedSlot : INDEX_NONE;
}

bool ABBBPlayerController::SubmitItemAdd(const FName ItemId, const int32 Quantity)
{
    ABBBCharacter *ItemCharacter = GetItemCharacter();
    if (!ItemCharacter || ItemId.IsNone() || Quantity <= 0) return false;
    ItemCharacter->SubmitInput(FBBBCharacterItemAddLocalControlPacket{{ItemId}, {Quantity}});
    return true;
}

bool ABBBPlayerController::SubmitItemMove(const int32 Source, const int32 Target, const FGuid InstanceId)
{
    ABBBCharacter *ItemCharacter = GetItemCharacter();
    if (!ItemCharacter || Source < 0 || Target < FBBBCharacterItemMoveLocalControlPacket::FirstEmptyWeaponQuickSlot
        || !InstanceId.IsValid())
    {
        return false;
    }
    // 拖动期间格子里的东西可能已经换了 除了位置还要提交当时拖动的实例编号
    ItemCharacter->SubmitInput(FBBBCharacterItemMoveLocalControlPacket{{Source}, {Target}, {InstanceId}});
    return true;
}

bool ABBBPlayerController::SubmitItemSelect(const int32 Slot)
{
    ABBBCharacter *ItemCharacter = GetItemCharacter();
    if (!ItemCharacter || Slot < INDEX_NONE)
    {
        return false;
    }
    ItemCharacter->SubmitInput(FBBBCharacterItemSelectLocalControlPacket{{Slot}});
    return true;
}

bool ABBBPlayerController::SubmitAppearancePreset(const FName PresetId)
{
    auto *ItemCharacter = Cast<ABBBCharacter>(GetPawn());
    if (!ItemCharacter || !IsLocalController() || PresetId.IsNone())
    {
        return false;
    }
    ItemCharacter->SubmitInput(FBBBCharacterAppearanceBaseLocalControlPacket{{TEXT("Soldier")}, {PresetId}});
    return true;
}

void ABBBPlayerController::GetItemOperationResult(int32 &Revision, int32 &SucceededCount, int32 &RejectedCount) const
{
    Revision = 0;
    SucceededCount = 0;
    RejectedCount = 0;
    if (const ABBBCharacter *ItemCharacter = GetItemCharacter())
    {
        const auto &Result = ItemCharacter->RuntimeData.Item.ReadCharacterItemOperationState();
        Revision = Result.Revision;
        SucceededCount = Result.SucceededCount;
        RejectedCount = Result.RejectedCount;
    }
}

void ABBBPlayerController::PlayerTick(const float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (!IsLocalController())
    {
        return;
    }
    if (!IsBackpackOpen() && GetWorld() && GetWorld()->GetTimeSeconds() < GameplayMouseLockUntil)
    {
        if (bShowMouseCursor || !PlayerInputSystem->IsInputEnabled())
        {
            SetMouseMenuMode(false);
        }
    }
    if (auto *LocalPlayer = GetLocalPlayer())
    {
        LocalPlayer->GetSubsystem<UBBBPlayerExplorationSystem>()->Update(*this);
        LocalPlayer->GetSubsystem<UBBBV01TutorialSubsystem>()->Update(*this, DeltaTime);
    }
    ABBBCharacter *ItemCharacter = GetItemCharacter();
    const int32 InventoryRevision = ItemCharacter ? ItemCharacter->RuntimeData.Item.ReadCharacterItemInventoryState().Revision : 0;
    const int32 BarRevision = ItemCharacter ? ItemCharacter->RuntimeData.Item.ReadCharacterItemBarState().Revision : 0;
    const int32 OperationRevision = ItemCharacter ? ItemCharacter->RuntimeData.Item.ReadCharacterItemOperationState().Revision : 0;
    AActor *Active = ItemCharacter ? ItemCharacter->GetHeldItem() : nullptr;
    // 控制器换了角色 先关掉仍在显示上一个角色物品的背包
    if (ObservedItemCharacter.Get() != ItemCharacter && IsBackpackOpen())
    {
        ToggleBackpack();
    }
    // 物品位置没变也可能换了快捷选择 所以这几份版本要分别比较
    if (ObservedItemCharacter.Get() != ItemCharacter || ObservedActiveItem.Get() != Active
        || ObservedInventoryRevision != InventoryRevision || ObservedItemBarRevision != BarRevision
        || ObservedItemOperationRevision != OperationRevision)
    {
        ObservedItemCharacter = ItemCharacter;
        ObservedActiveItem = Active;
        ObservedInventoryRevision = InventoryRevision;
        ObservedItemBarRevision = BarRevision;
        ObservedItemOperationRevision = OperationRevision;
        OnItemsChanged.Broadcast();
    }
}

int32 ABBBPlayerController::GetDiscoveredMaodieCount() const
{
    const auto *LocalPlayer = GetLocalPlayer();
    const auto *Exploration = LocalPlayer ? LocalPlayer->GetSubsystem<UBBBPlayerExplorationSystem>() : nullptr;
    return Exploration ? Exploration->GetDiscoveredCount() : 0;
}

double ABBBPlayerController::GetExplorationCompletionTime() const
{
    const auto *LocalPlayer = GetLocalPlayer();
    const auto *Exploration = LocalPlayer ? LocalPlayer->GetSubsystem<UBBBPlayerExplorationSystem>() : nullptr;
    return Exploration ? Exploration->GetCompletionTime() : -1.0;
}

bool ABBBPlayerController::SubmitQuickUse()
{
    auto *ItemCharacter = GetItemCharacter();
    if (!ItemCharacter || IsPlayerMenuOpen())
    {
        return false;
    }
    ItemCharacter->SubmitInput(FBBBCharacterItemQuickUseLocalControlPacket{});
    return true;
}

bool ABBBPlayerController::SubmitPrimaryUse()
{
    auto *ItemCharacter = GetItemCharacter();
    if (!ItemCharacter || IsPlayerMenuOpen())
    {
        return false;
    }
    ItemCharacter->SubmitInput(FBBBCharacterInteractionPrimaryLocalControlPacket{1});
    return true;
}

void ABBBPlayerController::QuickUse()
{
    SubmitQuickUse();
}

void ABBBPlayerController::QuickMelee()
{
    if (auto *ItemCharacter = GetItemCharacter(); ItemCharacter && !IsPlayerMenuOpen())
    {
        ItemCharacter->SubmitInput(FBBBCharacterQuickMeleeLocalControlPacket{});
    }
}

void ABBBPlayerController::NotifyV01SceneReady()
{
    if (!FBBBV01SceneReadinessProcessor::NotifyLocalReady(*this))
    {
        return;
    }
    if (HasAuthority())
    {
        FBBBV01SceneReadinessProcessor::AcceptAuthorityReady(*this);
        return;
    }
    ServerNotifyV01SceneReady();
}

void ABBBPlayerController::ServerNotifyV01SceneReady_Implementation()
{
    FBBBV01SceneReadinessProcessor::AcceptAuthorityReady(*this);
}

bool ABBBPlayerController::IsV01SceneReady() const
{
    const auto &State = V01RuntimeData.SceneReadiness.ReadV01SceneReadinessState();
    return HasAuthority() ? State.bAuthorityReady : State.bLocalReady;
}

void ABBBPlayerController::ClientPrepareV01SpawnView_Implementation(FVector Location, FRotator Rotation)
{
    if (!GetPawn())
    {
        SetInitialLocationAndRotation(Location, Rotation);
        SetViewTarget(this);
    }
}

void ABBBPlayerController::RequestStoryExtraction()
{
    if (UBBBOnlineSubsystem* Online = GetGameInstance() ? GetGameInstance()->GetSubsystem<UBBBOnlineSubsystem>() : nullptr)
    {
        Online->FlushLocalInventoryNow();
        if (HasAuthority())
        {
            Online->RequestStoryExtractionSuccess();
            return;
        }
    }
    ServerRequestStoryExtraction();
}

void ABBBPlayerController::ServerRequestStoryExtraction_Implementation()
{
    if (UBBBOnlineSubsystem* Online = GetGameInstance() ? GetGameInstance()->GetSubsystem<UBBBOnlineSubsystem>() : nullptr)
    {
        Online->RequestStoryExtractionSuccess();
    }
}
