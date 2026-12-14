#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/BBBMeleeEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/Core/Initialization/BBBMeleeInitializer.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/Core/Update/BBBMeleeUpdatePipeline.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/Core/Shutdown/BBBMeleeShutdown.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Network/BBBMeleeNetworkComponent.h"

ABBBMeleeEquipment::ABBBMeleeEquipment()
{
    NetworkComponent = CreateDefaultSubobject<UBBBMeleeNetworkComponent>(TEXT("MeleeNetwork"));
    BindInputState(RuntimeData.Parse.InputState);
    FBBBEquipmentUpdatePipeline::ConfigureTick(*this);
}

bool ABBBMeleeEquipment::InitializeRuntimeData()
{
    return FBBBMeleeInitializer{}.Initialize(*this);
}

void ABBBMeleeEquipment::ShutdownRuntimeData()
{
    FBBBMeleeShutdown{}.Shutdown(*this);
}

void ABBBMeleeEquipment::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    FBBBMeleeUpdatePipeline{}.Update(*this);
}

int32 ABBBMeleeEquipment::GetAttackSequence() const
{
    return RuntimeData.Action.ReadMeleeActionState().AttackSequence;
}

bool ABBBMeleeEquipment::IsContactOpen() const
{
    return RuntimeData.Action.ReadMeleeActionState().bContactOpen;
}

int32 ABBBMeleeEquipment::GetHitCount() const
{
    return RuntimeData.Action.ReadMeleeActionState().HitCount;
}

bool ABBBMeleeEquipment::CanSwitch() const
{
    return !RuntimeData.Action.ReadMeleeActionState().bAttacking;
}

bool ABBBMeleeEquipment::IsMeshHidden() const
{
    return RuntimeData.Action.ReadMeleeActionState().bHide;
}
