#pragma once
#include "CoreMinimal.h"
#include "BBBCharacterAppearanceDisplayState.generated.h"

/** 显示版本和失败重试 */
USTRUCT(BlueprintType)
struct FBBBCharacterAppearanceDisplayState final
{
    GENERATED_BODY()
    /** 本机正在从眼睛观察 */
    bool bHeadHidden = false;
    /** 已准备版本 */
    uint64 PreparedRevision = 0;
    /** 已应用版本 */
    uint64 AppliedRevision = 0;
    /** 上次完整应用是否成功 */
    bool bApplied = false;
    /** 下次允许重试的时刻 */
    float RetryAfterTime = 0;
};
