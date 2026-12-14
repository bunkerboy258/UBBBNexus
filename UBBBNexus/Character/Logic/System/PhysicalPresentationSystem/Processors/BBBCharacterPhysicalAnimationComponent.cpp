#include "BBBCharacterPhysicalAnimationComponent.h"

#include "Components/SkeletalMeshComponent.h"

void UBBBCharacterPhysicalAnimationComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    if (USkeletalMeshComponent* SkeletalMesh = GetSkeletalMesh(); IsValid(SkeletalMesh))
    {
        // 后面的物理动画更新要拿场景写锁 先等骨骼任务结束 避免双方互相等
        SkeletalMesh->GetBoneSpaceTransformsView();
    }

    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}
