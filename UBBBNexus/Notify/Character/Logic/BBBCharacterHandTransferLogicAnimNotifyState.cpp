#include "BBBWork/UBBBNexus/Notify/Character/Logic/BBBCharacterHandTransferLogicAnimNotifyState.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Interaction/FBBBHandTransferLocalControlPacket.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimNotifyQueue.h"

void UBBBCharacterHandTransferLogicAnimNotifyState::NotifyBegin(USkeletalMeshComponent *MeshComp, UAnimSequenceBase *,
    float, const FAnimNotifyEventReference &Reference)
{
    auto *Character = MeshComp ? Cast<ABBBCharacter>(MeshComp->GetOwner()) : nullptr;
    if (!Character || Character->IsNetworkMirror() || !Reference.IsActiveContext())
    {
        return;
    }
    const auto &Hand = Character->GetHandAction();
    if (Hand.IsActive())
    {
        Actions.FindOrAdd(MeshComp).Add(Reference.GetNotifyInstanceID(), Hand.Serial);
        Character->SubmitInput(FBBBHandTransferLocalControlPacket{{Hand.Serial}, {false}});
    }
}

void UBBBCharacterHandTransferLogicAnimNotifyState::NotifyEnd(USkeletalMeshComponent *MeshComp, UAnimSequenceBase *,
    const FAnimNotifyEventReference &Reference)
{
    auto *Bound = Actions.Find(MeshComp);
    uint64 Serial = 0;
    if (!Bound || !Bound->RemoveAndCopyValue(Reference.GetNotifyInstanceID(), Serial))
    {
        return;
    }
    if (Bound->IsEmpty())
    {
        Actions.Remove(MeshComp);
    }
    auto *Character = MeshComp ? Cast<ABBBCharacter>(MeshComp->GetOwner()) : nullptr;
    if (Character && !Character->IsNetworkMirror())
    {
        Character->SubmitInput(FBBBHandTransferLocalControlPacket{{Serial}, {true}});
    }
}
