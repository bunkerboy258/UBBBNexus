#pragma once
#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "BBBCharacterReadabilityPrimitive.generated.h"
class USkeletalMeshComponent;

/** 先记下组件原来的深度和模板设置 关闭轮廓显示时还要还原 */
USTRUCT()
struct FBBBCharacterReadabilityPrimitive
{
    GENERATED_BODY()
    /** 被标记的角色部件 */
    UPROPERTY()
    TWeakObjectPtr<USkeletalMeshComponent> Component;
    /** 原始自定义深度开关 */
    UPROPERTY()
    bool bCustomDepth = false;
    /** 原始模板值 */
    UPROPERTY()
    int32 Stencil = 0;
    /** 原始模板写入掩码 */
    UPROPERTY()
    ERendererStencilMask WriteMask = ERendererStencilMask::ERSM_Default;
};
