#pragma once
#include "CoreMinimal.h"
class ABBBCharacter;
class ABBBSMGEquipment;
class UBBBSMGDefinition;
class USkeletalMeshComponent;
class UWorld;
struct FBBBSMGRuntimeData;


/** 本次解析使用的运行数据和控制身份 */
struct FBBBSMGParseUpdateContext final
{
    /** 当前实例的运行数据 更新结束后仍由装备保留 */
    FBBBSMGRuntimeData &RuntimeData;
    /** 持有角色是否由本机控制 房主更新别人的角色时也为假 */
    bool bCausal = true;
};
