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
//定义当前编译单元使用的日志分类
// 声明控制器专用日志分类
DEFINE_LOG_CATEGORY_STATIC(LogBBBPlayerController, Log, All);

//创建并配置ABBB玩家控制器
ABBBPlayerController::ABBBPlayerController()
{
    //允许控制器参与服务器到客户端的属性复制
    bReplicates = true;
    //本地输入系统负责相机目标 避免联网接管角色时引擎自动切回角色视角
    bAutoManageActiveCameraTarget = false;
    PlayerInputSystem = CreateDefaultSubobject<UBBBPlayerInputSystem>(TEXT("PlayerInputSystem"));
    //在类默认对象构造期间加载所需资源
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultMappingContextAsset(TEXT("/Game/_Project/Input/IMC_Default.IMC_Default"));
    //资源加载成功后缓存角色使用的默认输入映射
    if (DefaultMappingContextAsset.Succeeded())
    {
        //保存默认映射供本地玩家进入游戏时注册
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

//绑定玩家输入动作
void ABBBPlayerController::SetupInputComponent()
{
    //先执行父类的绑定玩家输入动作
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::G, IE_Pressed, this, &ABBBPlayerController::QuickUse);
    InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ABBBPlayerController::QuickMelee);

    InputComponent->BindKey(EKeys::B, IE_Pressed, this, &ABBBPlayerController::ToggleBackpack);
    InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ABBBPlayerController::CycleQuickThrowable);

    // 每个运行时控制器独立创建菜单动作 避免构造阶段对象被蓝图默认值覆盖
    //创建不依赖资产文件的鼠标模式切换动作
    ToggleMouseAction = NewObject<UInputAction>(this, TEXT("IA_ToggleMouse"));
    //动作创建成功后声明其输入值为布尔触发
    if (ToggleMouseAction)
    {
        //让动作只表达按下或未按下两种状态
        ToggleMouseAction->ValueType = EInputActionValueType::Boolean;
    }
    //创建专用于鼠标模式切换的运行时映射上下文
    ToggleMouseIMC = NewObject<UInputMappingContext>(this, TEXT("IMC_ToggleMouse"));
    //映射与动作均有效时将 Escape 键绑定到切换动作
    if (ToggleMouseIMC && ToggleMouseAction)
    {
        //把鼠标切换动作映射到指定按键
        ToggleMouseIMC->MapKey(ToggleMouseAction, EKeys::Escape);
    }

    //将控制器输入组件转换为增强输入组件
    UEnhancedInputComponent *EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
    //EnhancedInput与ToggleMouseAction不满足时停止当前绑定玩家输入动作流程
    if (!ensureMsgf(EnhancedInput && PlayerInputSystem,
        TEXT("[BBBInput]增强输入组件或玩家输入组件缺失")))
    {
        //结束当前绑定玩家输入动作流程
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

    //把输入动作绑定到对应的控制器回调
    EnhancedInput->BindAction(ToggleMouseAction, ETriggerEvent::Started, this, &ABBBPlayerController::ToggleMouseCursor);
}

//进入游戏时建立运行依赖
void ABBBPlayerController::BeginPlay()
{
    //先执行父类的进入游戏时建立运行依赖
    Super::BeginPlay();
    //前置条件不满足时停止当前进入游戏时建立运行依赖流程
    if (!IsLocalController())
    {
        //结束当前进入游戏时建立运行依赖流程
        return;
    }
    //获取本控制器对应的本地玩家对象
    ULocalPlayer *LocalPlayer = GetLocalPlayer();
    //缺少本地玩家时无法访问增强输入子系统
    if (!LocalPlayer)
    {
        //结束当前读取Local玩家流程
        return;
    }
    ItemView = CreateWidget<UBBBPlayerItemView>(this, UBBBPlayerItemView::StaticClass());
    if (ensureMsgf(ItemView, TEXT("[BBBItems]玩家物品界面创建失败")))
    {
        ItemView->AddToPlayerScreen();
    }
    //获取负责管理本地输入映射上下文的增强输入子系统
    UEnhancedInputLocalPlayerSubsystem *Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
    //增强输入子系统未建立时停止注册映射
    if (!Subsystem)
    {
        //结束当前读取Local玩家流程
        return;
    }
    //默认映射存在时注册角色基础输入
    if (DefaultMappingContext)
    {
        //按配置优先级启用默认输入映射
        Subsystem->AddMappingContext(DefaultMappingContext, MappingContextPriority);
    }
    //鼠标切换映射存在时以更高优先级注册
    if (ToggleMouseIMC)
    {
        //确保 Escape 切换不会被默认映射覆盖
        Subsystem->AddMappingContext(ToggleMouseIMC, MappingContextPriority + 1);
    }
    SetMouseMenuMode(false);
}

//切换鼠标指针与游戏输入模式
void ABBBPlayerController::ToggleMouseCursor()
{
    //前置条件不满足时停止当前切换鼠标指针与游戏输入模式流程
    if (!IsLocalController())
    {
        //结束当前切换鼠标指针与游戏输入模式流程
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
    if (GFrameCounter == BackpackClosedFrame)
    {
        return;
    }
    //切换鼠标菜单输入模式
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

//切换鼠标菜单输入模式
void ABBBPlayerController::SetMouseMenuMode(bool bEnabled)
{
    PlayerInputSystem->SetInputEnabled(!bEnabled);
    //启用菜单模式时同时保留界面与游戏输入
    if (bEnabled)
    {
        //创建游戏与界面共用的输入模式
        FInputModeGameAndUI InputMode;
        //鼠标被视口捕获时仍保持指针可见
        InputMode.SetHideCursorDuringCapture(false);
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        if (auto* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
        {
            Viewport->SetMouseCaptureMode(EMouseCaptureMode::NoCapture);
            Viewport->SetMouseLockMode(EMouseLockMode::DoNotLock);
        }
        //应用界面可交互的输入模式
        SetInputMode(InputMode);
        //显示鼠标指针供菜单操作
        bShowMouseCursor = true;
        //结束当前设置InputMode流程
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
    if (ObservedItemCharacter.Get() != ItemCharacter && IsBackpackOpen())
    {
        ToggleBackpack();
    }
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
    ItemCharacter->SubmitInput(FBBBCharacterInteractionPrimaryLocalControlPacket{});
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
