#pragma once
#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/DomainData/States/BBBCharacterPhysicalPresentationState.h"
#include "BBBCharacterPhysicalPresentationDomainState.generated.h"

/** 记录角色当前的物理表现 包括布偶状态和起身时要用的快照 */
USTRUCT()
struct FBBBCharacterPhysicalPresentationDomainState final
{
    GENERATED_BODY()
  public:
    /** @return 已应用的物理表现状态 */
    const FBBBCharacterPhysicalPresentationState &ReadPhysicalPresentationState() const
    {
        return PhysicalPresentationState;
    }

  private:
    friend class FBBBCharacterParseSystem;
    friend class FBBBCharacterPhysicalPresentationProcessor;
    friend class FBBBCharacterRagdollCaptureProcessor;
    friend class FBBBCharacterGetUpCandidateProcessor;
    friend class FBBBCharacterPhysicalPhaseProcessor;
    friend class FBBBCharacterKnockdownProcessor;
    friend class FBBBCharacterFallProcessor;
    /** 独立物理表现应用记录 */
    UPROPERTY(Transient)
    FBBBCharacterPhysicalPresentationState PhysicalPresentationState;
};
