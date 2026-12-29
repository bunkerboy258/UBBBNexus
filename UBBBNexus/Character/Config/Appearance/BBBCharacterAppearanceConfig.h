#pragma once
#include "CoreMinimal.h"
#include "Engine/SkeletalMesh.h"
#include "BBBCharacterAppearanceConfig.generated.h"

/** 实例模板的固定身体和空槽内搭 */
USTRUCT(BlueprintType)
struct FBBBCharacterAppearanceConfig
{
    GENERATED_BODY()

    /** 固定头部 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "固定头部", ToolTip = "固定头部"))
    TObjectPtr<USkeletalMesh> Head = nullptr;
    /** 固定头发 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "固定头发", ToolTip = "固定头发"))
    TObjectPtr<USkeletalMesh> Hair = nullptr;
    /** 固定胡须 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "固定胡须", ToolTip = "固定胡须"))
    TObjectPtr<USkeletalMesh> Beard = nullptr;
    /** 基础手臂 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "基础手臂", ToolTip = "基础手臂"))
    TObjectPtr<USkeletalMesh> Hands = nullptr;
    /** 基础上衣 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "基础上衣", ToolTip = "基础上衣"))
    TObjectPtr<USkeletalMesh> Upper = nullptr;
    /** 基础下装 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "基础下装", ToolTip = "基础下装"))
    TObjectPtr<USkeletalMesh> Lower = nullptr;
    /** 使用深色手臂 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "使用深色手臂", ToolTip = "使用深色手臂"))
    bool bDarkSkin = false;
    /** 本地角色独占的模板缓冲标记 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (DisplayName = "角色轮廓模板值", ClampMin = "1", ClampMax = "255"))
    int32 ReadabilityStencil = 251;
    /** 内侧轮廓的屏幕像素宽度 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (DisplayName = "内侧轮廓宽度", ClampMin = "0", ClampMax = "2"))
    float InnerOutlineWidth = 1.0f;
    /** 内侧轮廓混合强度 零值关闭 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (DisplayName = "内侧轮廓强度", ClampMin = "0", ClampMax = "1"))
    float InnerOutlineOpacity = 0.10f;
};
