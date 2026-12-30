#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/Processors/BBBCharacterInteractionObservationProcessor.h"

#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/Context/BBBCharacterNetworkUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBCharacterInteractionNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/States/BBBCharacterInteractionSelectionState.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/ExternalDomain/States/BBBCharacterNetworkIdentityState.h"
#include "BBBWork/UBBBNexus/Character/Network/BBBCharacterNetworkComponent.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Network/BBBEquipmentNetworkComponent.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/States/BBBCharacterInteractionUseState.h"

void FBBBCharacterInteractionObservationProcessor::Update(FBBBCharacterNetworkUpdateContext &Context) const
{
    auto *Character = Cast<ABBBCharacter>(Context.NetworkComponent.GetOwner());
    if (Character && Character->GetEquipmentNetworkComponent())
    {
        Character->GetEquipmentNetworkComponent()->DeliverPending();
    }

    // 使用物品和更换手上装备分开同步 临时使用不需要换掉装备
    if (Character)
    {
        const auto &Fact = Context.Data.Interaction.ReadInteractionUseState().Fact;
        if (Fact.Revision > Context.InteractionObservation.UseRevision)
        {
            if (Context.NetworkIdentityState.bHasAuthority)
            {
                Context.NetworkComponent.ReplicateUse(Fact);
            }
            if (!Context.NetworkIdentityState.bHasAuthority && Context.NetworkIdentityState.bLocallyControlled)
            {
                Context.NetworkComponent.ServerSubmitUse(Fact);
            }
            Context.InteractionObservation.UseRevision = Fact.Revision;
        }
    }

    const auto &Item = Context.Interaction;
    auto &Sent = Context.InteractionObservation;
    if (Sent.Generation == Item.ActiveGeneration && Sent.HandRevision == Item.HandAction.Revision)
    {
        return;
    }
    if (Context.NetworkIdentityState.bHasAuthority)
    {
        Context.NetworkComponent.ReplicateInteraction(Item.ActiveItemId, Item.ActiveGeneration, Item.HandAction);
    }
    else if (Context.NetworkIdentityState.bLocallyControlled)
    {
        Context.NetworkComponent.ServerSubmitInteraction(Item.ActiveItemId, Item.ActiveGeneration, Item.HandAction);
    }
    Sent.Generation = Item.ActiveGeneration;
    Sent.HandRevision = Item.HandAction.Revision;
}
