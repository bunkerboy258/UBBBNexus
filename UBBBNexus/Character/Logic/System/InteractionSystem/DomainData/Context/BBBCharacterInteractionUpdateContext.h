#pragma once
#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
class ABBBCharacter;
class USkeletalMeshComponent;
class AActor;
struct FBBBCharacterRuntimeData;

/** 先选出这次要拿的物品 再把选择结果交给负责挂接的处理器 */
struct FBBBCharacterInteractionUpdateContext final
{
    ABBBCharacter &Character;
    USkeletalMeshComponent &CharacterMesh;
    FBBBCharacterRuntimeData &RuntimeData;
    /** 物品要挂到角色网格上的哪个位置 */
    FName RightHandSocketName = NAME_None;
    bool bIsMirror = true;
    /** 希望拿在手里的物品 有选择结果时为空代表收起 */
    AActor *DesiredItem = nullptr;
    /** 镜像收到物品编号后查到的类型 需要时再创建显示用的实例 */
    TSubclassOf<AActor> PendingItemClass;
    /** 没有结果就保持原样 避免查不到配置时把手里的物品卸掉 */
    bool bHasSelectionResult = false;
    /** 同一件物品重新拿起时也要能分清是哪一次持有 */
    uint64 DesiredGeneration = 0;
};
