#pragma once

#include "CoreMinimal.h"
#include "BBBCharacterAnimationLayerState.generated.h"

class UAnimInstance;

/** 记住角色现在链接的动画层 下一次先比较再决定要不要重新链接 */
USTRUCT()
struct FBBBCharacterAnimationLayerState final
{
    GENERATED_BODY()

    /** 当前已经链接到角色主动画蓝图的动画层类 */
    UPROPERTY(Transient)
    TSubclassOf<UAnimInstance> LinkedAnimationLayerClass;
};
