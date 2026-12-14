#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Base/BBBConsumable.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Base/Config/BBBConsumableDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Network/BBBEquipmentNetworkComponent.h"
#include "BBBWork/UBBBNexus/Item/Wearable/Catalog/BBBWearableCatalog.h"
#include "BBBWork/UBBBNexus/Character/Logic/Core/Initialization/BBBCharacterInitializer.h"
#include "BBBWork/UBBBNexus/Character/Logic/Core/Shutdown/BBBCharacterShutdown.h"
#include "BBBWork/UBBBNexus/Character/Network/BBBCharacterNetworkComponent.h"
#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/Processors/BBBCharacterHitReactionComponent.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/Processors/BBBCharacterPhysicalAnimationComponent.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/Controller.h"

ABBBCharacter::ABBBCharacter()
{
    HitReaction = CreateDefaultSubobject<UBBBCharacterHitReactionComponent>(TEXT("HitReaction"));
    PhysicalAnimation = CreateDefaultSubobject<UBBBCharacterPhysicalAnimationComponent>(TEXT("PhysicalAnimation"));
    EquipmentNetworkComponent = CreateDefaultSubobject<UBBBEquipmentNetworkComponent>(TEXT("EquipmentNetwork"));

    //启用帧更新
    PrimaryActorTick.bCanEverTick = true;

    //允许网络同步
    bReplicates = true;
    //由引擎同步角色根组件的位置与旋转
    SetReplicateMovement(true);
    // 关闭移动组件默认抢在角色之前更新的行为 具体 Tick 排队顺序由主管线统一注册
    UCharacterMovementComponent *Movement = GetCharacterMovement();
    Movement->bTickBeforeOwner = false;

    // 角色朝向交给移动与朝向系统控制 不由移动组件自动转向
    Movement->bOrientRotationToMovement = false;
    Movement->bUseControllerDesiredRotation = false;
    //限制自动转向速度
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 720.0f, 0.0f);
    //保留空中调整移动方向的能力
    GetCharacterMovement()->AirControl = 0.25f;
    //阻止控制器俯仰直接旋转角色胶囊体
    bUseControllerRotationPitch = false;
    //角色朝向统一交给移动与朝向系统处理
    bUseControllerRotationYaw = false;
    //阻止控制器横滚直接旋转角色胶囊体
    bUseControllerRotationRoll = false;

    //将骨骼网格下移到胶囊体底部
    GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
    //将骨骼网格前轴对齐角色前进方向
    GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
    /*其实非必要 一般是蓝图里调整*/

    //创建负责收发角色状态的网络组件
    CharacterNetworkComponent = CreateDefaultSubobject<UBBBCharacterNetworkComponent>(TEXT("CharacterNetworkComponent"));
}

void ABBBCharacter::BeginPlay()
{
    Super::BeginPlay();
    FBBBCharacterInitializer::Initialize(*this);

}

//------------------------------------------------------------------------------

void ABBBCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // 结束游戏时先停止延迟更新并收束装备实例
    FBBBCharacterShutdown::Shutdown(*this);

    Super::EndPlay(EndPlayReason);
}

void ABBBCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    // 角色主 Tick 只负责启动这一轮更新 CMC 移动后的处理见 LateUpdate
    CharacterUpdatePipeline.Update(DeltaSeconds);
}

//------------------------------------------------------------------------------

void ABBBCharacter::RegisterActorTickFunctions(bool bRegister)
{
    Super::RegisterActorTickFunctions(bRegister);

    CharacterUpdatePipeline.RegisterTickFunctions(*this, bRegister);
}

//------------------------------------------------------------------------------

bool ABBBCharacter::ShouldReplicateAcceleration() const
{
    return true;
}

float ABBBCharacter::TakeDamage(float DamageAmount, const FDamageEvent &DamageEvent,
    AController *EventInstigator, AActor *DamageCauser)
{
    FHitResult Hit;
    FVector Direction;
    DamageEvent.GetBestHitInfo(this, DamageCauser, Hit, Direction);
    FBBBHitContribution Value{DamageAmount, Hit.BoneName, Hit.ImpactPoint, Direction};
    SubmitInput(FBBBCharacterDamageLocalControlPacket{{Value}});
    return DamageAmount;
}

//------------------------------------------------------------------------------

bool ABBBCharacter::IsNetworkMirror() const
{
    return RuntimeData.External.ReadNetworkIdentityState().bIsMirror;
}

bool ABBBCharacter::HasNetworkAuthority() const
{
    return RuntimeData.External.ReadNetworkIdentityState().bHasAuthority;
}

UBBBEquipmentNetworkComponent *ABBBCharacter::GetEquipmentNetworkComponent() const
{
    return EquipmentNetworkComponent;
}

FVector ABBBCharacter::GetMovementVelocity() const
{
    return GetVelocity();
}

bool ABBBCharacter::TryGetRightHandWorldTransform(FTransform &OutTransform) const
{
    const USkeletalMeshComponent *CharacterMesh = GetMesh();
    const FName HandBoneName(TEXT("hand_r"));
    if (!ensureMsgf(CharacterMesh && CharacterMesh->GetBoneIndex(HandBoneName) != INDEX_NONE,
        TEXT("角色 %s 缺少 hand_r 骨骼"), *GetName()))
    {
        return false;
    }

    OutTransform = CharacterMesh->GetSocketTransform(HandBoneName, RTS_World);
    return true;
}

EBBBCharacterMontageSlot ABBBCharacter::ClassifyMontageSlot(FName SlotName)
{
    if (SlotName == BBBCharacterMontageSlots::FullBody)
    {
        return EBBBCharacterMontageSlot::FullBody;
    }

    if (SlotName == BBBCharacterMontageSlots::UpperBody)
    {
        return EBBBCharacterMontageSlot::UpperBody;
    }

    if (SlotName == BBBCharacterMontageSlots::FullBodyAdditivePreAim)
    {
        return EBBBCharacterMontageSlot::FullBodyAdditivePreAim;
    }

    if (SlotName == BBBCharacterMontageSlots::UpperBodyAdditive)
    {
        return EBBBCharacterMontageSlot::UpperBodyAdditive;
    }

    if (SlotName == BBBCharacterMontageSlots::AdditiveHitReact)
    {
        return EBBBCharacterMontageSlot::AdditiveHitReact;
    }

    return EBBBCharacterMontageSlot::Unknown;
}



ABBBEquipment *ABBBCharacter::GetHeldEquipment() const
{
    return Cast<ABBBEquipment>(GetHeldItem());
}

UBBBItemDefinition *ABBBCharacter::GetHeldItemDefinition() const
{
    if (const auto *Equipment = GetHeldEquipment())
    {
        return Equipment->GetDefinition();
    }
    return nullptr;
}

bool ABBBCharacter::CanWearAppearance(FName ItemId) const
{
    const auto &Config = GetCharacterConfig();
    const auto *Entry = Config.Item.WearableCatalog ? Config.Item.WearableCatalog->FindItem(ItemId) : nullptr;
    if (!Entry)
    {
        return false;
    }
    const FName WearSlot = Entry->Definition->WearSlot;
    const auto &Inventory = RuntimeData.Item.ReadCharacterItemInventoryState();
    return Inventory.WearSlots.Contains(WearSlot) && FBBBCharacterAppearanceSelectionProcessor::CanWear(
        Config.Appearance, RuntimeData.Appearance.ReadCharacterAppearanceStyleState(), *Entry, WearSlot);
}

FGuid ABBBCharacter::GetHeldItemIdentity() const
{
    const auto &Inventory = RuntimeData.Item.ReadCharacterItemInventoryState();
    for (const auto &Item : Inventory.Slots)
    {
        if (Item.HeldInstance && Item.HeldInstance == GetHeldItem())
        {
            return Item.InstanceId;
        }
    }
    return {};
}

int32 ABBBCharacter::GetHeldItemQuantity() const
{
    const auto &Inventory = RuntimeData.Item.ReadCharacterItemInventoryState();
    for (const auto &Item : Inventory.Slots)
    {
        if (Item.HeldInstance && Item.HeldInstance == GetHeldItem())
        {
            return Item.Quantity;
        }
    }
    return 0;
}

int32 ABBBCharacter::GetCharacterUseSerial() const
{
    return RuntimeData.Interaction.ReadInteractionUseState().UseSerial;
}
UBBBConsumable *ABBBCharacter::GetActiveConsumable() const
{
    return RuntimeData.Interaction.ReadInteractionUseState().Runtime.Get();
}
