#pragma once
#include "CoreMinimal.h"
class ABBBCharacter;
class ABBBMinigunEquipment;
class UBBBMinigunDefinition;
class USkeletalMeshComponent;
class UWorld;
struct FBBBMinigunRuntimeData;


/** 本次解析使用的运行数据和控制身份 */
struct FBBBMinigunParseUpdateContext final
{
    /** 当前实例的运行数据 更新结束后仍由装备保留 */
    FBBBMinigunRuntimeData &RuntimeData;
    /** 持有角色是否由本机控制 房主更新别人的角色时也为假 */
    bool bCausal = true;
};
