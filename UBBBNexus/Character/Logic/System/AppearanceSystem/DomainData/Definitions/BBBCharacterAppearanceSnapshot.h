#pragma once
#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/DomainData/Definitions/BBBCharacterAppearancePart.h"
#include "BBBCharacterAppearanceSnapshot.generated.h"

/** 这份外观选择可以发给其他玩家 对方按同一份数据还原 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBCharacterAppearanceSnapshot final
{
    GENERATED_BODY()
    /** 完整部件结果 */
    UPROPERTY(BlueprintReadOnly)
    TArray<FBBBCharacterAppearancePart> Parts;
    /** 整体污渍强度 */
    UPROPERTY(BlueprintReadOnly)
    float Dirt = 0.0f;
    /** 整体磨损强度 */
    UPROPERTY(BlueprintReadOnly)
    float Weathering = 0.0f;
    /** 完整结果版本 */
    UPROPERTY()
    uint64 Revision = 0;
    /** @return 是否满足外观输入与传输的结构限制 */
    bool IsValid() const;
};
