#pragma once
#include "CoreMinimal.h"
#include "BBBCharacterControlState.generated.h"

/** 已裁决的角色控制状态 */
USTRUCT()
struct FBBBCharacterControlState final
{
    GENERATED_BODY()

    /** 世界空间移动输入 */
    FVector MoveWorld = FVector::ZeroVector;

    /** 世界空间角色朝向 */
    FRotator FacingWorld = FRotator::ZeroRotator;

    /** 世界空间瞄准目标 */
    FVector AimTargetWorld = FVector::ZeroVector;

    /** 本帧准星射线的世界起点 */
    FVector AimRayOrigin = FVector::ZeroVector;

    /** 本帧准星射线的单位方向 只提供目标点的输入使用零向量 */
    FVector AimRayDirection = FVector::ZeroVector;

    /** 是否保持瞄准 */
    bool bAim = false;

    /** 输入适配层已有开火意图的只读消费快照 不裁决射击 */
    bool bFire = false;

    /** 是否请求跑步 */
    bool bRun = false;

    /** 是否请求蹲伏 */
    bool bCrouch = false;

    /** 是否请求跳跃 */
    bool bJump = false;
};
