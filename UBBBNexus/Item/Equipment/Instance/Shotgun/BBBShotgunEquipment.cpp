#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/BBBShotgunEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/Core/Initialization/BBBShotgunInitializer.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/Core/Update/BBBShotgunUpdatePipeline.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/Core/Shutdown/BBBShotgunShutdown.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Network/BBBShotgunNetworkComponent.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Config/BBBShotgunDefinition.h"
#include "Components/SkeletalMeshComponent.h"

ABBBShotgunEquipment::ABBBShotgunEquipment()
{
    NetworkComponent = CreateDefaultSubobject<UBBBShotgunNetworkComponent>(TEXT("ShotgunNetwork"));
    BindInputState(RuntimeData.Parse.InputState);
    FBBBEquipmentUpdatePipeline::ConfigureTick(*this);
}

bool ABBBShotgunEquipment::TryGetMuzzleTransform(FTransform &OutTransform) const
{
    OutTransform = FTransform::Identity;
    const UBBBShotgunDefinition *ShotgunDefinition = Cast<UBBBShotgunDefinition>(GetDefinition());
    const USkeletalMeshComponent *Mesh = GetEquipmentSkeletalMesh();
    if (!ShotgunDefinition || !Mesh || !Mesh->DoesSocketExist(ShotgunDefinition->MuzzleSocketName))
    {
        return false;
    }

    const FTransform Muzzle = Mesh->GetSocketTransform(ShotgunDefinition->MuzzleSocketName, RTS_World);
    if (!Muzzle.IsValid())
    {
        return false;
    }

    OutTransform = Muzzle;
    return true;
}

bool ABBBShotgunEquipment::InitializeRuntimeData()
{
    return FBBBShotgunInitializer{}.Initialize(*this);
}

void ABBBShotgunEquipment::ShutdownRuntimeData()
{
    FBBBShotgunShutdown{}.Shutdown(*this);
}

void ABBBShotgunEquipment::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    FBBBShotgunUpdatePipeline{}.Update(*this);
}

void ABBBShotgunEquipment::EmitShot_Implementation(const FTransform &MuzzleTransform)
{
    // 这个回调默认留空 实体的创建另由动作处理器提交
}

bool ABBBShotgunEquipment::ReadAmmoDisplay(int32 &Loaded, int32 &Capacity, bool &bContinuous) const
{
    Loaded = GetLoadedAmmo();
    Capacity = GetAmmoCapacity();
    bContinuous = true;
    return Capacity > 0;
}

bool ABBBShotgunEquipment::CanQuickUse() const
{
    const auto &State = RuntimeData.Action.ReadShotgunActionState();
    return !State.bIsReloading && !State.bFireBlocked;
}

bool ABBBShotgunEquipment::IsMeshHidden() const
{
    return RuntimeData.Action.ReadShotgunActionState().bHide;
}
