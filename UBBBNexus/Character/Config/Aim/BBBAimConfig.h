#pragma once

#include "CoreMinimal.h"
#include "BBBAimConfig.generated.h"

/** 瞄准动画表现配置 */
USTRUCT(BlueprintType)
struct FBBBAimAnimationConfig
{
    GENERATED_BODY()

    /** 计算瞄准IK起点时使用的角色骨骼 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "瞄准 IK 起始骨骼名"))
    FName AimIKOriginBoneName = FName("spine_03");

    /** 近距离深度突变需要持续的确认时间 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "瞄准", meta = (DisplayName = "近距深度确认时间", ClampMin = "0", Units = "s"))
    float DepthConfirmSeconds = 0.035f;

    /** 接受新深度后完成过渡的时间 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "瞄准", meta = (DisplayName = "近距深度过渡时间", ClampMin = "0", Units = "s"))
    float DepthBlendSeconds = 0.040f;

};
