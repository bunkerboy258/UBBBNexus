#pragma once
#include "CoreMinimal.h"
#include "BBBCharacterAppearanceDisplayAttachment.generated.h"
class USkeletalMesh;
class UMaterialInterface;

/** 给蓝图装配这件附件用的网格和材质 */
USTRUCT(BlueprintType)
struct FBBBCharacterAppearanceDisplayAttachment final
{
    GENERATED_BODY()
    /** 已加载附件模型 */
    UPROPERTY(BlueprintReadOnly)
    TObjectPtr<USkeletalMesh> Mesh = nullptr;
    /** 按模型材质槽排列的独立实例 */
    UPROPERTY(BlueprintReadOnly)
    TArray<TObjectPtr<UMaterialInterface>> Materials;
};
