#pragma once
#include "CoreMinimal.h"
class ABBBCharacter;
class ABBBShotgunEquipment;
class UBBBShotgunDefinition;
class USkeletalMeshComponent;
class UWorld;
struct FBBBShotgunRuntimeData;


/** 这次检查网络变化时使用的角色和装备数据 */
struct FBBBShotgunNetworkUpdateContext final
{
    /** 当前更新的装备实例 */
    ABBBShotgunEquipment &Equipment;
    /** 拿着这件装备的角色 */
    ABBBCharacter &Character;
    /** 当前实例的运行数据 更新结束后仍由装备保留 */
    FBBBShotgunRuntimeData &RuntimeData;
    /** 持有角色是否由本机控制 房主更新别人的角色时也为假 */
    bool bCausal = true;
};
