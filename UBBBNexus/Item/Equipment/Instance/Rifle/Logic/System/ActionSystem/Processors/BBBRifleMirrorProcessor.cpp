#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleMirrorProcessor.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/Context/BBBRifleActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleProjectileProcessor.h"

void FBBBRifleMirrorProcessor::Update(FBBBRifleActionUpdateContext &Context)
{
    auto &State = Context.RuntimeData.Action.ActionState;
    if (!State.bHasProcessedFrame || State.LastProcessedFireSequence == State.FireSequence
        || FMath::Abs(Context.Character.GetActionTime() - State.ShotTime) > 0.35)
    {
        return;
    }

    State.LastFireTimeSeconds = Context.World.GetTimeSeconds();
    FBBBRifleProjectileProcessor::SpawnProjectile(Context);
}
