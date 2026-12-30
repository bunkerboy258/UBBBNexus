#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterMuzzleProcessor.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"

#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/Context/BBBCharacterAnimationUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "Components/SkeletalMeshComponent.h"

void FBBBCharacterMuzzleProcessor::Update(FBBBCharacterAnimationUpdateContext &Context) const
{
    FBBBCharacterAnimationFactState &State = Context.RuntimeData.Animation.AnimationFactState;
    State.MuzzleTransformHandRSpace = FTransform::Identity;
    // 这一帧可能刚换了装备 先让上一把的挂点失效
    State.bHasMuzzle = false;

    const ABBBEquipment *Equipment =
        Context.Character.GetHeldEquipment();
    // 背负状态的枪口随躯干运动 不能被当成右手空间的瞄准依据
    if (!IsValid(Equipment) || Context.InteractionSelectionState.HandAction.IsOnBack())
    {
        return;
    }

    FTransform MuzzleWorld;
    if (!Equipment->TryGetMuzzleTransform(MuzzleWorld))
    {
        return;
    }

    const FName HandBoneName(TEXT("hand_r"));
    if (Context.CharacterMesh.GetBoneIndex(HandBoneName) == INDEX_NONE)
    {
        return;
    }

    const FTransform HandWorld = Context.CharacterMesh.GetSocketTransform(HandBoneName, RTS_World);
    const FTransform MuzzleHandRSpace = MuzzleWorld.GetRelativeTransform(HandWorld);
    if (!MuzzleHandRSpace.IsValid())
    {
        return;
    }

    State.MuzzleTransformHandRSpace = MuzzleHandRSpace;
    // 新挂接的装备要先完成自己的首次更新 才能依据它的显枪状态发布双手目标
    const uint64 Generation = Context.Character.GetItemGeneration();
    State.bHasMuzzle = State.MuzzleGeneration == Generation && !Equipment->IsMeshHidden();
    State.MuzzleGeneration = Generation;
}
