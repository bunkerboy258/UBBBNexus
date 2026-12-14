#pragma once
#include "CoreMinimal.h"
class ABBBCharacter;
class ABBBMinigunEquipment;
class UBBBMinigunDefinition;
class USkeletalMeshComponent;
class UWorld;
struct FBBBMinigunRuntimeData;


/** 本次更新动画时使用的角色和装备数据 */
struct FBBBMinigunAnimationUpdateContext final
{
    /** 当前更新的装备实例 */
    ABBBMinigunEquipment &Equipment;
    /** 拿着这件装备的角色 */
    ABBBCharacter &Character;
    /** 这件装备自己的骨骼网格 */
    USkeletalMeshComponent &WeaponMesh;
    /** 这件装备使用的只读配置 */
    const UBBBMinigunDefinition &Definition;
    /** 当前实例的运行数据 更新结束后仍由装备保留 */
    FBBBMinigunRuntimeData &RuntimeData;
    /** 装备所在的世界 */
    UWorld &World;
    /** 持有角色是否由本机控制 房主更新别人的角色时也为假 */
    bool bCausal = true;
};
