#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/BBBMinigunEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/Core/Initialization/BBBMinigunInitializer.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/Core/Update/BBBMinigunUpdatePipeline.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/Core/Shutdown/BBBMinigunShutdown.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Network/BBBMinigunNetworkComponent.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Config/BBBMinigunDefinition.h"
#include "Components/SkeletalMeshComponent.h"

ABBBMinigunEquipment::ABBBMinigunEquipment()
{
    NetworkComponent = CreateDefaultSubobject<UBBBMinigunNetworkComponent>(TEXT("MinigunNetwork"));
    BindInputState(RuntimeData.Parse.InputState);
    FBBBEquipmentUpdatePipeline::ConfigureTick(*this);
}

bool ABBBMinigunEquipment::TryGetMuzzleTransform(FTransform &OutTransform) const
{
    OutTransform = FTransform::Identity;
    const UBBBMinigunDefinition *MinigunDefinition = Cast<UBBBMinigunDefinition>(GetDefinition());
    const USkeletalMeshComponent *Mesh = GetEquipmentSkeletalMesh();
    if (!MinigunDefinition || !Mesh || !Mesh->DoesSocketExist(MinigunDefinition->MuzzleSocketName))
    {
        return false;
    }

    const FTransform Muzzle = Mesh->GetSocketTransform(MinigunDefinition->MuzzleSocketName, RTS_World);
    if (!Muzzle.IsValid())
    {
        return false;
    }

    OutTransform = Muzzle;
    return true;
}

bool ABBBMinigunEquipment::InitializeRuntimeData()
{
    return FBBBMinigunInitializer{}.Initialize(*this);
}

void ABBBMinigunEquipment::ShutdownRuntimeData()
{
    FBBBMinigunShutdown{}.Shutdown(*this);
}

void ABBBMinigunEquipment::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    FBBBMinigunUpdatePipeline{}.Update(*this);
}

void ABBBMinigunEquipment::EmitShot_Implementation(const FTransform &MuzzleTransform)
{
    // 这个回调默认留空 实体的创建另由动作处理器提交
}

bool ABBBMinigunEquipment::ReadAmmoDisplay(int32 &Loaded, int32 &Capacity, bool &bContinuous) const
{
    Loaded = GetLoadedAmmo();
    Capacity = GetAmmoCapacity();
    bContinuous = true;
    return Capacity > 0;
}

bool ABBBMinigunEquipment::CanQuickUse() const
{
    const auto &State = RuntimeData.Action.ReadMinigunActionState();
    return !State.bIsReloading && !State.bFireBlocked;
}

bool ABBBMinigunEquipment::IsMeshHidden() const
{
    return RuntimeData.Action.ReadMinigunActionState().bHide;
}
