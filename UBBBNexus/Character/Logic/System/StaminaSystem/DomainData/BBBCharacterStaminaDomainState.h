#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/StaminaSystem/DomainData/States/BBBCharacterStaminaState.h"
#include "BBBCharacterStaminaDomainState.generated.h"

class FBBBCharacterStaminaProcessor;
class FBBBCharacterParseSystem;

/** 记录这名角色的体力 供输入解析和体力更新共用 */
USTRUCT()
struct FBBBCharacterStaminaDomainState final
{
    GENERATED_BODY()

    /** @return 当前体力结果 */
    const FBBBCharacterStaminaState &ReadStaminaState() const
    {
        return StaminaState;
    }

  private:
    friend class FBBBCharacterStaminaProcessor;
    friend class FBBBCharacterParseSystem;

    /** 当前体力结果 */
    UPROPERTY(Transient)
    FBBBCharacterStaminaState StaminaState;
};
