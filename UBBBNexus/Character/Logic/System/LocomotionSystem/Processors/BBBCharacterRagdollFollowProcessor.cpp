#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/Processors/BBBCharacterRagdollFollowProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/Context/BBBCharacterMovementFactContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "GameFramework/Character.h"

void FBBBCharacterRagdollFollowProcessor::Update(FBBBCharacterMovementFactContext &Context) const
{
    const auto &Physical = Context.RuntimeData.PhysicalPresentation.ReadPhysicalPresentationState();
    if (!Physical.bRagdoll)
    {
        return;
    }
    // 布偶的网格已经和胶囊分开 这里只把角色位置跟到骨盆 刚体仍然由物理模拟
    Context.Character.SetActorLocation(Physical.PelvisLocation, false, nullptr, ETeleportType::TeleportPhysics);
}
