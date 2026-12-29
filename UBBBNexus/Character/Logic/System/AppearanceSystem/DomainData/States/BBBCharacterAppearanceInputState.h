#pragma once
#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/DomainData/Definitions/BBBCharacterAppearanceSnapshot.h"
#include "BBBCharacterAppearanceInputState.generated.h"

/** 角色外观的待消费输入状态 */
USTRUCT(BlueprintType)
struct FBBBCharacterAppearanceInputState
{
    GENERATED_BODY()

    /** 本帧收到的镜像结果 */
    TArray<FBBBCharacterAppearanceSnapshot> PendingSelections;
};
