#pragma once
#include "CoreMinimal.h"
class ABBBCharacter;
class ABBBRifleEquipment;
class UBBBRifleDefinition;
class USkeletalMeshComponent;
class UWorld;
struct FBBBRifleRuntimeData;

/** 仅在本次解析时借用黑板. bCausal 决定读取本地请求还是镜像结果. */
struct FBBBRifleParseUpdateContext final
{
    /** 当前实例的运行数据 更新结束后仍由装备保留 */
    FBBBRifleRuntimeData &RuntimeData;

    /** 持有角色是否由本机控制 房主更新别人的角色时也为假 */
    bool bCausal = true;
};
