#pragma once
#include "CoreMinimal.h"
class ABBBCharacter;
class ABBBRifleEquipment;
class UBBBRifleDefinition;
class USkeletalMeshComponent;
class UWorld;
struct FBBBRifleRuntimeData;

/** 动作更新期间借用的对象与配置. 本轮结束后需要保留的数据写回 RuntimeData. */
struct FBBBRifleActionUpdateContext final
{
    /** 当前更新的装备实例 */
    ABBBRifleEquipment &Equipment;

    /** 拿着这件装备的角色 */
    ABBBCharacter &Character;

    /** 这件装备自己的骨骼网格 */
    USkeletalMeshComponent &WeaponMesh;

    /** 这件装备使用的只读配置 */
    const UBBBRifleDefinition &Definition;

    /** 当前实例的运行数据 更新结束后仍由装备保留 */
    FBBBRifleRuntimeData &RuntimeData;

    /** 装备所在的世界 */
    UWorld &World;

    /** 持有角色是否由本机控制 房主更新别人的角色时也为假 */
    bool bCausal = true;
};
