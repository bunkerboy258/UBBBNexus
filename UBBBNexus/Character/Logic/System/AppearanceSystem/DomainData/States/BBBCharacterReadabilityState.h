#pragma once
#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/DomainData/Definitions/BBBCharacterReadabilityPrimitive.h"
#include "BBBCharacterReadabilityState.generated.h"

/** 记录本机为角色轮廓改过哪些组件和它们原来的设置 */
USTRUCT()
struct FBBBCharacterReadabilityState
{
    GENERATED_BODY()
    /** 生命周期结束时需要恢复的部件属性 */
    UPROPERTY(Transient)
    TArray<FBBBCharacterReadabilityPrimitive> Primitives;
};
