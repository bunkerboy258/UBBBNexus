#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/Core/Initialization/BBBRifleInitializer.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/Core/Update/BBBRifleUpdatePipeline.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/Core/Shutdown/BBBRifleShutdown.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Network/BBBRifleNetworkComponent.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"

ABBBRifleEquipment::ABBBRifleEquipment()
{
    NetworkComponent = CreateDefaultSubobject<UBBBRifleNetworkComponent>(TEXT("RifleNetwork"));
    BindInputState(RuntimeData.Parse.InputState);
    FBBBEquipmentUpdatePipeline::ConfigureTick(*this);
}

bool ABBBRifleEquipment::TryGetMuzzleTransform(FTransform &OutTransform) const
{
    OutTransform = FTransform::Identity;
    const UBBBRifleDefinition *RifleDefinition = Cast<UBBBRifleDefinition>(GetDefinition());
    const USkeletalMeshComponent *Mesh = GetEquipmentSkeletalMesh();
    if (!RifleDefinition || !Mesh || !Mesh->DoesSocketExist(RifleDefinition->MuzzleSocketName))
    {
        return false;
    }

    const FTransform Muzzle = Mesh->GetSocketTransform(RifleDefinition->MuzzleSocketName, RTS_World);
    if (!Muzzle.IsValid())
    {
        return false;
    }

    OutTransform = Muzzle;
    return true;
}

//// 生命周期. Tick 只转交主管线 系统顺序见 FBBBRifleUpdatePipeline::UpdateInstance

bool ABBBRifleEquipment::InitializeRuntimeData()
{
    return FBBBRifleInitializer{}.Initialize(*this);
}

void ABBBRifleEquipment::ShutdownRuntimeData()
{
    FBBBRifleShutdown{}.Shutdown(*this);
}

void ABBBRifleEquipment::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    FBBBRifleUpdatePipeline{}.Update(*this);
}

void ABBBRifleEquipment::EmitShot_Implementation(const FTransform &MuzzleTransform)
{
    // 这个回调默认留空 实体的创建另由动作处理器提交
}

//// 界面读取当前动作结果 不维护第二份计数

bool ABBBRifleEquipment::ReadAmmoDisplay(int32 &Loaded, int32 &Capacity, bool &bContinuous) const
{
    Loaded = GetLoadedAmmo();
    Capacity = GetAmmoCapacity();
    bContinuous = true;
    return Capacity > 0;
}

bool ABBBRifleEquipment::CanQuickUse() const
{
    const auto &State = RuntimeData.Action.ReadRifleActionState();
    return !State.bIsReloading && !State.bFireBlocked;
}

bool ABBBRifleEquipment::IsMeshHidden() const
{
    return RuntimeData.Action.ReadRifleActionState().bHide;
}


bool ABBBRifleEquipment::ResolveCharacterActionStart(const UAnimMontage &Montage, double &InOutStart) const
{
    const auto &Action = RuntimeData.Action.ReadRifleActionState();
    const auto *Config = Cast<UBBBRifleDefinition>(GetDefinition());
    if (!Config || (Config->CharacterReloadMontage != &Montage && !Config->BodyReloads.ContainsByPredicate(
        [&Montage](const TObjectPtr<UAnimMontage> &Asset) { return Asset.Get() == &Montage; })))
    {
        return true;
    }
    if (!Action.bIsReloading || Config->BodyReload(Action.ReloadPose) != &Montage)
    {
        return false;
    }
    InOutStart = Action.ReloadStartTime;
    return true;
}
