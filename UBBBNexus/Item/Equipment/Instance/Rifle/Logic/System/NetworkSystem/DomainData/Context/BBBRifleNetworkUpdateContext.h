#pragma once
#include "CoreMinimal.h"
class ABBBCharacter;
class ABBBRifleEquipment;
class UBBBRifleDefinition;
class USkeletalMeshComponent;
class UWorld;
struct FBBBRifleRuntimeData;

/** 网络观察期间借用的实例与持有角色. 本地控制权和网络权威分别判断. */
struct FBBBRifleNetworkUpdateContext final
{
    /** 当前更新的装备实例 */
    ABBBRifleEquipment &Equipment;

    /** 拿着这件装备的角色 */
    ABBBCharacter &Character;

    /** 当前实例的运行数据 更新结束后仍由装备保留 */
    FBBBRifleRuntimeData &RuntimeData;

    /** 持有角色是否由本机控制 房主更新别人的角色时也为假 */
    bool bCausal = true;
};
