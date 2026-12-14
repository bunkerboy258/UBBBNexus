#include "BBBWork/UBBBNexus/Notify/Character/Logic/BBBCharacterEquipmentContactWindowLogicAnimNotifyState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Interaction/FBBBCharacterInteractionBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Interaction/FBBBCharacterInteractionEndContactLocalControlPacket.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimNotifyQueue.h"
void UBBBCharacterEquipmentContactWindowLogicAnimNotifyState::NotifyBegin(USkeletalMeshComponent *MeshComp, UAnimSequenceBase *,
    float, const FAnimNotifyEventReference &Reference)
{
    auto *Character = MeshComp ? Cast<ABBBCharacter>(MeshComp->GetOwner()) : nullptr;
    if (!Character || Character->IsNetworkMirror() || !Reference.IsActiveContext())
    {
        return;
    }
    ABBBEquipment *Equipment = Character->GetHeldEquipment();
    const int32 Token = Reference.GetNotifyInstanceID();
    if (!Equipment || !ensureMsgf(Token >= 0, TEXT("装备动画通知缺少播放实例标识")))
    {
        return;
    }
    // 区间结束时按播放编号找回原来的接收者 不把旧通知发给刚换上的装备
    Recipients.FindOrAdd(MeshComp).Add(Token, Equipment);
    Character->SubmitInput(FBBBCharacterInteractionBeginContactLocalControlPacket{{Equipment}, {Token}});
}
void UBBBCharacterEquipmentContactWindowLogicAnimNotifyState::NotifyEnd(USkeletalMeshComponent *MeshComp, UAnimSequenceBase *,
    const FAnimNotifyEventReference &Reference)
{
    auto *Character = MeshComp ? Cast<ABBBCharacter>(MeshComp->GetOwner()) : nullptr;
    auto *Bound = Recipients.Find(MeshComp);
    if (!Bound)
    {
        return;
    }
    const int32 Token = Reference.GetNotifyInstanceID();
    TWeakObjectPtr<ABBBEquipment> Equipment;
    if (!Bound->RemoveAndCopyValue(Token, Equipment))
    {
        return;
    }
    if (Bound->IsEmpty())
    {
        Recipients.Remove(MeshComp);
    }
    if (Character && !Character->IsNetworkMirror() && Equipment.IsValid())
    {
        Character->SubmitInput(FBBBCharacterInteractionEndContactLocalControlPacket{{Equipment}, {Token}});
    }
}
