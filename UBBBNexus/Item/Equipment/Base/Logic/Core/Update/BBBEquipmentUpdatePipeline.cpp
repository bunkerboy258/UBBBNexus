#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Update/BBBEquipmentUpdatePipeline.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "Components/SkeletalMeshComponent.h"

void FBBBEquipmentUpdatePipeline::ConfigureTick(ABBBEquipment &Equipment)
{
    Equipment.PrimaryActorTick.bCanEverTick = true;
    Equipment.PrimaryActorTick.bStartWithTickEnabled = false;
    Equipment.PrimaryActorTick.TickGroup = TG_PostUpdateWork;
    Equipment.PrimaryActorTick.EndTickGroup = TG_PostUpdateWork;

    // 装备上的挂点会跟着动画移动 网格更新完再让装备读取
    if (USkeletalMeshComponent *Mesh = Equipment.GetEquipmentSkeletalMesh())
    {
        Equipment.PrimaryActorTick.AddPrerequisite(Mesh, Mesh->PrimaryComponentTick);
    }
}

void FBBBEquipmentUpdatePipeline::Update(ABBBEquipment &Equipment) const
{
    if (!Equipment.IsInitialized())
    {
        return;
    }

    // 动画可以临时把模型藏起来 只要角色还拿着这件装备 就继续保留运行状态
    if (!Equipment.IsEquipped())
    {
        Equipment.ShutdownRuntimeData();
        return;
    }

    UpdateInstance(Equipment);
}
