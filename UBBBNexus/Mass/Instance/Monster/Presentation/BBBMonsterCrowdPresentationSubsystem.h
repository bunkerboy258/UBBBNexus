#pragma once

#include "Mass/EntityHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "BBBMonsterCrowdInstance.h"
#include "BBBMonsterCrowdPresentationSubsystem.generated.h"

class UAnimBank;
class UInstancedSkinnedMeshComponent;
class USkeletalMesh;

/** 按实际身体共享的中远距离 GPU AnimBank 骨骼实例批次 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterCrowdPresentationSubsystem final : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    UBBBMonsterCrowdPresentationSubsystem();
    virtual void Deinitialize() override;

    bool HasPresentation(FMassEntityHandle Entity) const;
    /** 提前为指定骨架构建并注册 GPU Crowd 实例组件 消除首次接近或切换时的编译卡顿 */
    bool Prewarm(USkeletalMesh& Mesh);
    bool Present(FMassEntityHandle Entity, USkeletalMesh& Mesh, const FTransform& Target,
        int32 Sequence, uint32 VariationSeed, float DeathProgress, const FVector& DeathDirection, float Alpha, FTransform& Display);
    void EndFrame();
    int32 GetInstanceCount() const { return Instances.Num(); }
    bool IsEnabled() const;

private:
    UInstancedSkinnedMeshComponent* GetOrCreateComponent(USkeletalMesh& Mesh);
    void RemoveInstance(const FBBBMonsterCrowdInstance& Instance);

    UPROPERTY(Transient)
    TMap<TObjectPtr<USkeletalMesh>, TObjectPtr<UAnimBank>> LoadedBanks;

    UPROPERTY(Transient)
    TMap<TObjectPtr<USkeletalMesh>, TObjectPtr<UInstancedSkinnedMeshComponent>> Components;

    TSet<TWeakObjectPtr<USkeletalMesh>> UnsupportedBodies;
    TSet<TWeakObjectPtr<UInstancedSkinnedMeshComponent>> ReadyComponents;
    TMap<FMassEntityHandle, FBBBMonsterCrowdInstance> Instances;
    uint64 Frame = 1;
};
