#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ItemSystem/DomainData/States/BBBCharacterItemInventoryState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ItemSystem/DomainData/States/BBBCharacterItemBarState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ItemSystem/DomainData/States/BBBCharacterItemOperationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ItemSystem/DomainData/States/BBBCharacterItemUseState.h"
#include "BBBCharacterItemDomainState.generated.h"

/** 背包和快捷栏各自记录状态 移动物品时还要处理对应的使用关系 */
USTRUCT(BlueprintType)
struct FBBBCharacterItemDomainState final
{
    GENERATED_BODY()

public:
  /** @return 当次消耗品运行时的只读拥有关系 */
  const FBBBCharacterItemUseState &ReadCharacterItemUseState() const
  {
      return ItemUseState;
  }

    /** @return 真实背包只读状态 */
    const FBBBCharacterItemInventoryState &ReadCharacterItemInventoryState() const
    {
        return ItemInventoryState;
    }

    /** @return 快捷选择与目标主手物品只读状态 */
    const FBBBCharacterItemBarState &ReadCharacterItemBarState() const
    {
        return ItemBarState;
    }

    /** @return 待消费操作及完成结果只读状态 */
    const FBBBCharacterItemOperationState &ReadCharacterItemOperationState() const
    {
        return ItemOperationState;
    }

private:
    friend class FBBBCharacterItemSystem;
    friend class FBBBCharacterParseSystem;
    friend class FBBBCharacterItemAcquisitionProcessor;
    friend class FBBBCharacterItemInventoryProcessor;
    friend class FBBBCharacterItemLifecycleProcessor;
    friend class FBBBCharacterItemBarProcessor;
    friend class FBBBCharacterItemSystemTest;

    /** 当次使用对象的拥有关系 */
    UPROPERTY(Transient)
    FBBBCharacterItemUseState ItemUseState;
    /** 唯一真实物品存储 */
    UPROPERTY()
    FBBBCharacterItemInventoryState ItemInventoryState;

    /** 背包上层物品栏语义 */
    UPROPERTY()
    FBBBCharacterItemBarState ItemBarState;

    /** 输入与完成结果 */
    UPROPERTY()
    FBBBCharacterItemOperationState ItemOperationState;
};
