#include "BBBMonsterPhysicalAnimationComponent.h"

#include "Components/SkeletalMeshComponent.h"

void UBBBMonsterPhysicalAnimationComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    if (USkeletalMeshComponent* SkeletalMesh = GetSkeletalMesh(); IsValid(SkeletalMesh))
    {
        // 骨骼混合任务也要用到场景锁 在物理动画拿写锁之前先等它做完
        SkeletalMesh->GetBoneSpaceTransformsView();
    }

    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}
