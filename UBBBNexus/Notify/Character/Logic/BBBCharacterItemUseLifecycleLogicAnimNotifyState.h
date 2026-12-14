#pragma once
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "BBBCharacterItemUseLifecycleLogicAnimNotifyState.generated.h"

/** 跟踪一次物品使用动作 结束时把原来的物品和编号交还角色 */
UCLASS(meta = (DisplayName = "角色物品UseLifecycle"))
class ABBB_EVAC_API UBBBCharacterItemUseLifecycleLogicAnimNotifyState final : public UAnimNotifyState
{
    GENERATED_BODY()
public:
    virtual void NotifyBegin(USkeletalMeshComponent *Mesh, UAnimSequenceBase *Animation, float Duration, const FAnimNotifyEventReference &Reference) override;
    virtual void NotifyEnd(USkeletalMeshComponent *Mesh, UAnimSequenceBase *Animation, const FAnimNotifyEventReference &Reference) override;
private:
  TMap<TWeakObjectPtr<USkeletalMeshComponent>, TWeakObjectPtr<UObject>> Recipients;
  TMap<TWeakObjectPtr<USkeletalMeshComponent>, uint64> Generations;
  TMap<TWeakObjectPtr<USkeletalMeshComponent>, int32> Tokens;
  TMap<TWeakObjectPtr<USkeletalMeshComponent>, FGuid> Instances;
};
