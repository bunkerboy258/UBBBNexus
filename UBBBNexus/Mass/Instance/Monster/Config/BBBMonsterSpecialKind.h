#pragma once

#include "CoreMinimal.h"
#include "BBBMonsterSpecialKind.generated.h"

/** 特感使用的具体战斗方式 */
UENUM(BlueprintType)
enum class EBBBMonsterSpecialKind : uint8
{
    None,
    Charger,
    Spitter,
    Stalker,
    /** 无法踉跄的重甲尸潮核心 可触发集体强化 */
    Tank UMETA(DisplayName = "Tank")
};
