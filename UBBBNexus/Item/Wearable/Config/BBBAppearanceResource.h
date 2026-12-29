#pragma once
#include "CoreMinimal.h"
#include "Engine/SkeletalMesh.h"
#include "BBBAppearanceResource.generated.h"

/** 编译完成的整件穿戴资源 */
USTRUCT(BlueprintType)
struct FBBBAppearanceResource final
{
    GENERATED_BODY()
    /** 组合网格 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "组合网格", ToolTip = "组合网格"))
    TSoftObjectPtr<USkeletalMesh> Mesh;
    /** 深色手臂组合网格 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "深色手臂组合网格", ToolTip = "深色手臂组合网格"))
    TSoftObjectPtr<USkeletalMesh> DarkMesh;
    /** 戴帽时放下兜帽的网格型号 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "戴帽时放下兜帽的网格型号", ToolTip = "戴帽时放下兜帽的网格型号"))
    FName HoodDown;
    /** 遮挡胡须 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "遮挡胡须", ToolTip = "遮挡胡须"))
    bool bCoversBeard = false;
    /** 遮挡头发 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "穿戴", meta = (DisplayName = "遮挡头发", ToolTip = "遮挡头发"))
    bool bCoversHair = false;
};
