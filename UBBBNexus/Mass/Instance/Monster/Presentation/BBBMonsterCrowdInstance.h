#pragma once

#include "InstanceDataTypes.h"

class UInstancedSkinnedMeshComponent;

/** 一个可视实例及其 AnimBank 槽位 */
struct FBBBMonsterCrowdInstance final
{
    TWeakObjectPtr<UInstancedSkinnedMeshComponent> Component;
    FPrimitiveInstanceId Id;
    int32 BankSlot = INDEX_NONE;
    FTransform Display = FTransform::Identity;
    FVector DeathTravel = FVector::ZeroVector;
    uint64 SeenFrame = 0;
};
