#pragma once

#include "CoreMinimal.h"
#include "BBBEquipmentAnimationFacts.generated.h"

/** 给动画图读取的握持姿势 每次更新一起提交位置 旋转和有效标记 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBEquipmentAnimationFacts
{
    GENERATED_BODY()

    /** 左手目标的位置以角色的 hand_r 骨骼为原点 */
    UPROPERTY(BlueprintReadOnly)
    FVector LeftHandTargetHandRSpace = FVector::ZeroVector;

    /** 左手握持目标相对角色 hand_r 骨骼的旋转 */
    UPROPERTY(BlueprintReadOnly)
    FRotator LeftHandTargetHandRSpaceRotation = FRotator::ZeroRotator;

    /** 这一帧是否有可用的左手目标 */
    UPROPERTY(BlueprintReadOnly)
    bool bHasLeftHandTarget = false;

};
