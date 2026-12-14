
#pragma once
#include "CoreMinimal.h"
#include "BBBAimState.generated.h"

USTRUCT(BlueprintType)
/** 瞄准是否生效以及本轮使用的世界空间目标点 */
struct FBBBAimState final
{
    GENERATED_BODY()

    //是否保持瞄准姿态
    UPROPERTY(BlueprintReadOnly, meta = (DisplayName = "正在瞄准"))
    bool bIsAiming = false;

    //理想瞄准目标点的世界坐标
    UPROPERTY(BlueprintReadOnly, meta = (DisplayName = "世界空间瞄准目标"))
    FVector AimTargetWorld = FVector::ZeroVector;

    /** 角色实际交给动画的世界空间瞄准点 */
    FVector PoseAimTargetWorld = FVector::ZeroVector;

};
