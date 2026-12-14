#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/BBBCharacterPhysicalPresentationSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/DomainData/Context/BBBCharacterPhysicalPresentationUpdateContext.h"

void FBBBCharacterPhysicalPresentationSystem::Initialize(ABBBCharacter &InCharacter, FBBBCharacterRuntimeData &InData,
                                                         USkeletalMeshComponent &InMesh,
                                                         UBBBCharacterHitReactionComponent &InReaction,
                                                         UPhysicalAnimationComponent &InPhysicalAnimation)
{
    Character = &InCharacter;
    Data = &InData;
    Mesh = &InMesh;
    Reaction = &InReaction;
    PhysicalAnimation = &InPhysicalAnimation;
}

void FBBBCharacterPhysicalPresentationSystem::Update() const
{
    if (!Character || !Data || !Mesh || !Reaction || !PhysicalAnimation)
    {
        return;
    }
    FBBBCharacterPhysicalPresentationUpdateContext Context{*Character, *Data, *Mesh, *Reaction, *PhysicalAnimation};
    // 先收集击倒和下落的影响 再检查身体周围有没有位置起身
    KnockdownProcessor.Update(Context);
    FallProcessor.Update(Context);
    CandidateProcessor.Update(Context);
    PhaseProcessor.Update(Context);
    Processor.Update(Context);
}

void FBBBCharacterPhysicalPresentationSystem::CapturePhysics() const
{
    if (!Character || !Data || !Mesh || !Reaction || !PhysicalAnimation)
    {
        return;
    }
    FBBBCharacterPhysicalPresentationUpdateContext Context{*Character, *Data, *Mesh, *Reaction, *PhysicalAnimation};
    CaptureProcessor.Update(Context);
}
