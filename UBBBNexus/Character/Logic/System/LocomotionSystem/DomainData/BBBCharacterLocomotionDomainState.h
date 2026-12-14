#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/States/BBBCharacterLocomotionState.h"
#include "BBBCharacterLocomotionDomainState.generated.h"

class FBBBCharacterLocomotionSystem;
class FBBBCharacterLocomotionProcessor;
class FBBBCharacterParseSystem;

/** 保存角色跨帧使用的移动状态 */
USTRUCT()
struct FBBBCharacterLocomotionDomainState final
{
    GENERATED_BODY()

public:
    /** @return 角色当前移动状态 */
    const FBBBCharacterLocomotionState &ReadLocomotionState() const
    {
        return LocomotionState;
    }

private:
    friend class FBBBCharacterRecoveryMovementProcessor;
    friend class FBBBCharacterLifeMovementProcessor;
    friend class FBBBCharacterLocomotionSystem;
    friend class FBBBCharacterLocomotionProcessor;
    friend class FBBBCharacterMovementFactProcessor;
    friend class FBBBCharacterParseSystem;

    /** 角色当前移动状态 */
    UPROPERTY(Transient)
    FBBBCharacterLocomotionState LocomotionState;
};
