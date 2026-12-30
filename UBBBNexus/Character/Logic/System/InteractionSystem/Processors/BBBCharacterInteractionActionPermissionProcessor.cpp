#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterInteractionActionPermissionProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/Context/BBBCharacterInteractionUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
void FBBBCharacterInteractionActionPermissionProcessor::Update(FBBBCharacterInteractionUpdateContext &Context) const
{
    auto &Use = Context.RuntimeData.Interaction.InteractionUseState;
    auto *Equipment = Context.Character.GetHeldEquipment();
    // 切换要同时满足角色没有被占用和手中装备允许切换
    Use.bSwitchAllowed = !Use.bBusy && !Context.Character.GetHandAction().IsActive() && (!Equipment || Equipment->CanSwitch());
    Use.bQuickUseAllowed = Use.bSwitchAllowed && (!Equipment || Equipment->CanQuickUse());
}
