#include "BBBWork/UBBBNexus/Notify/Equipment/Logic/BBBEquipmentAllowFireLogicAnimNotify.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentAllowFireLocalControlPacket.h"
#include "Components/SkeletalMeshComponent.h"

void UBBBEquipmentAllowFireLogicAnimNotify::Notify(USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase*, const FAnimNotifyEventReference&)
{
    if (!MeshComp)
    {
        return;
    }
    ABBBEquipment* Equipment = Cast<ABBBEquipment>(MeshComp->GetOwner());
    // 镜像也会播放同一段动画 只让持有者这一端把通知送入装备
    if (IsValid(Equipment) && Equipment->IsEquipped() && !Equipment->IsMirror())
    {
        Equipment->SubmitInput(FBBBEquipmentAllowFireLocalControlPacket<>{});
    }
}
