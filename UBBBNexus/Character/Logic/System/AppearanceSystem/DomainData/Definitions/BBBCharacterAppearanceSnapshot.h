#pragma once
#include "CoreMinimal.h"
#include "BBBCharacterAppearanceSnapshot.generated.h"

/** 这份外观选择可以发给其他玩家 对方按同一份数据还原 */
USTRUCT(BlueprintType)
struct ABBB_EVAC_API FBBBCharacterAppearanceSnapshot final
{
    GENERATED_BODY()
    /** 按固定八槽顺序解析完毕的显示型号 空值使用实例基础部件 */
    UPROPERTY(BlueprintReadOnly)
    TArray<FName> Parts;
    /** 已决定的发型可见性 */
    UPROPERTY(BlueprintReadOnly)
    bool bShowHair = false;
    /** 已决定的胡须可见性 */
    UPROPERTY(BlueprintReadOnly)
    bool bShowBeard = false;
    /** 完整结果版本 */
    UPROPERTY()
    uint64 Revision = 0;
    /** @return 是否满足外观输入与传输的结构限制 */
    bool IsValid() const;
};
