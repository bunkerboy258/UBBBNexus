#pragma once
#include "CoreMinimal.h"
class ABBBMeleeEquipment;
class ABBBCharacter;
class USkeletalMeshComponent;
class UBBBMeleeDefinition;
class UWorld;
struct FBBBMeleeRuntimeData;
/** 本次动作更新要用的对象和数据 */
struct FBBBMeleeActionUpdateContext final
{
    /** 当前更新的装备实例 */
    ABBBMeleeEquipment &Equipment;
    /** 拿着这件装备的角色 */
    ABBBCharacter &Character;
    /** 这件装备自己的骨骼网格 */
    USkeletalMeshComponent &WeaponMesh;
    /** 这件装备使用的只读配置 */
    const UBBBMeleeDefinition &Definition;
    /** 当前实例的运行数据 更新结束后仍由装备保留 */
    FBBBMeleeRuntimeData &RuntimeData;
    /** 装备所在的世界 */
    UWorld &World;
    /** 持有角色是否由本机控制 房主更新别人的角色时也为假 */
    bool bCausal;
};
