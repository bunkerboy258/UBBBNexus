#pragma once
#include "CoreMinimal.h"
class ABBBCharacter;
class ABBBSniperEquipment;
class UBBBSniperDefinition;
class USkeletalMeshComponent;
class UWorld;
struct FBBBSniperRuntimeData;


/** 本次更新动画时使用的角色和装备数据 */
struct FBBBSniperAnimationUpdateContext final
{
    /** 当前更新的装备实例 */
    ABBBSniperEquipment &Equipment;
    /** 拿着这件装备的角色 */
    ABBBCharacter &Character;
    /** 这件装备自己的骨骼网格 */
    USkeletalMeshComponent &WeaponMesh;
    /** 这件装备使用的只读配置 */
    const UBBBSniperDefinition &Definition;
    /** 当前实例的运行数据 更新结束后仍由装备保留 */
    FBBBSniperRuntimeData &RuntimeData;
    /** 装备所在的世界 */
    UWorld &World;
    /** 持有角色是否由本机控制 房主更新别人的角色时也为假 */
    bool bCausal = true;
};
