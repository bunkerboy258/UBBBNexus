#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Reload/FBBBEquipmentLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Reload/FBBBEquipmentInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentSecondaryLocalControlPacket.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimInstance.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Network/BBBEquipmentNetworkComponent.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/AuthorityFact/Equipment/FBBBEquipmentEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentEndContactLocalControlPacket.h"
#include "Components/ArrowComponent.h"
#include "Components/SkeletalMeshComponent.h"

ABBBEquipment::ABBBEquipment()
{
    SetActorEnableCollision(false);

    EquipmentRoot = CreateDefaultSubobject<UArrowComponent>(TEXT("EquipmentRoot"));
    SetRootComponent(EquipmentRoot);

    EquipmentSkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("EquipmentSkeletalMesh"));
    EquipmentSkeletalMesh->SetupAttachment(EquipmentRoot);
    EquipmentSkeletalMesh->PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
    EquipmentSkeletalMesh->PrimaryComponentTick.EndTickGroup = TG_PostUpdateWork;
    EquipmentSkeletalMesh->SetCanEverAffectNavigation(false);
    EquipmentSkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    EquipmentSkeletalMesh->SetGenerateOverlapEvents(false);
}

FVector ABBBEquipment::GetVelocity() const
{
    const ABBBCharacter *Character = Cast<ABBBCharacter>(GetOwner());
    if (IsValid(Character))
    {
        return Character->GetMovementVelocity();
    }

    return Super::GetVelocity();
}

void ABBBEquipment::BeginPlay()
{
    Super::BeginPlay();

    // 装备自己完成初始化 持有者仅检查结果并管理演员生命周期
    bInitialized = InitializeRuntimeData();
    ensureMsgf(bInitialized, TEXT("装备 %s 初始化失败"), *GetName());
}

FName ABBBEquipment::GetEquipmentId() const
{
    return Definition ? Definition->ItemId : NAME_None;
}

TSubclassOf<UAnimInstance> ABBBEquipment::GetCharacterAnimationLayerClass() const
{
    return Definition ? Definition->CharacterAnimationLayerClass : nullptr;
}

bool ABBBEquipment::TryGetAttachmentOffset(FTransform &OutOffset) const
{
    if (!Definition)
    {
        return false;
    }

    OutOffset = Definition->SpawnOffset;
    return true;
}

USkeletalMeshComponent *ABBBEquipment::GetEquipmentSkeletalMesh() const
{
    return EquipmentSkeletalMesh;
}

UBBBEquipmentAnimInstance *ABBBEquipment::GetEquipmentAnimationInstance() const
{
    return EquipmentAnimationInstance;
}

bool ABBBEquipment::TryGetMuzzleTransform(FTransform &OutTransform) const
{
    OutTransform = FTransform::Identity;
    return false;
}







bool ABBBEquipment::IsMirror() const
{
    const ABBBCharacter *Character = Cast<ABBBCharacter>(GetOwner());
    // 装备跟随持有角色的控制权 没有角色时按镜像处理
    return !Character || Character->IsNetworkMirror();
}

bool ABBBEquipment::IsEquipped() const
{
    const ABBBCharacter *Character = Cast<ABBBCharacter>(GetOwner());
    // 放进背包时也可能已经有了 Owner 还要看角色现在手上拿的是不是它
    return Character && Character->GetHeldEquipment() == this;
}











UBBBEquipmentNetworkComponent *ABBBEquipment::GetNetworkComponent() const
{
    return NetworkComponent;
}

void ABBBEquipment::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (bInitialized)
    {
        ShutdownRuntimeData();
    }

    Super::EndPlay(EndPlayReason);
}











bool ABBBEquipment::ReadAmmoDisplay(int32 &Loaded, int32 &Capacity, bool &bContinuous) const
{
    Loaded = 0;
    Capacity = 0;
    bContinuous = false;
    return false;
}

bool ABBBEquipment::CanSwitch() const
{
    return true;
}

bool ABBBEquipment::CanQuickUse() const
{
    return CanSwitch();
}
