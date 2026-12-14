#include "BBBWork/UBBBNexus/Notify/Equipment/Logic/BBBEquipmentLoadAmmoLogicAnimNotifyState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Reload/FBBBEquipmentLoadAmmoLocalControlPacket.h"
#include "Components/SkeletalMeshComponent.h"

void UBBBEquipmentLoadAmmoLogicAnimNotifyState::NotifyBegin(USkeletalMeshComponent *MeshComp, UAnimSequenceBase *, float,
    const FAnimNotifyEventReference &)
{
    ABBBEquipment *Equipment = MeshComp ? Cast<ABBBEquipment>(MeshComp->GetOwner()) : nullptr;
    if (!Equipment || !Equipment->IsEquipped() || Equipment->IsMirror())
    {
        return;
    }

    // 把通知交给当前装备 具体实例在下一次解析输入时处理
    Equipment->SubmitInput(FBBBEquipmentLoadAmmoLocalControlPacket<>{});
}
