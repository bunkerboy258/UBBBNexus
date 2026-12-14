#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Initialization/BBBEquipmentInitializer.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimInstance.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentDefinition.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Notify/Equipment/Display/BBBEquipmentDisplaySubsystem.h"

bool FBBBEquipmentInitializer::Initialize(ABBBEquipment &Equipment) const
{
    if (!ensureMsgf(
        IsValid(Equipment.Definition) && !Equipment.Definition->ItemId.IsNone()
            && Equipment.EquipmentSkeletalMesh,
        TEXT("装备 %s 缺少有效静态配置 装备标识或骨骼网格"),
        *Equipment.GetClass()->GetName()))
    {
        return false;
    }

    Equipment.EquipmentSkeletalMesh->SetSkeletalMesh(Equipment.Definition->EquipmentMesh);
    Equipment.EquipmentSkeletalMesh->SetAnimInstanceClass(Equipment.Definition->EquipmentAnimationClass);
    Equipment.EquipmentAnimationInstance = Cast<UBBBEquipmentAnimInstance>(
        Equipment.EquipmentSkeletalMesh->GetAnimInstance());
    if (!ensureMsgf(
        Equipment.EquipmentAnimationInstance,
        TEXT("装备 %s 没有创建有效的 UBBBEquipmentAnimInstance"),
        *Equipment.Definition->ItemId.ToString()))
    {
        return false;
    }

    const float MinTargetDistance = Equipment.Definition->MinTargetDistance;
    if (FMath::IsFinite(MinTargetDistance) && MinTargetDistance >= 0.0f)
    {
        Equipment.EquipmentAnimationInstance->MinTargetDistance = MinTargetDistance;
    }

    // 公共网格和配置已经检查过 再由具体装备建立自己的运行状态
    if (!InitializeInstance(Equipment))
    {
        return false;
    }
    if (auto *Display = Equipment.GetWorld()->GetSubsystem<UBBBEquipmentDisplaySubsystem>())
    {
        Display->Prepare(*Equipment.Definition);
    }
    return true;
}
