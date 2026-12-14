#pragma once
#include "CoreMinimal.h"
class ABBBCharacter;
class ABBBLMGEquipment;
class UBBBLMGDefinition;
class USkeletalMeshComponent;
class UWorld;
struct FBBBLMGRuntimeData;


/** 本次解析使用的运行数据和控制身份 */
struct FBBBLMGParseUpdateContext final
{
    /** 当前实例的运行数据 更新结束后仍由装备保留 */
    FBBBLMGRuntimeData &RuntimeData;
    /** 持有角色是否由本机控制 房主更新别人的角色时也为假 */
    bool bCausal = true;
};
