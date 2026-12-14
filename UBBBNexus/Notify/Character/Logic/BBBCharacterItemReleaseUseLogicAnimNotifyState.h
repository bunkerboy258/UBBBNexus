#pragma once
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "BBBCharacterItemReleaseUseLogicAnimNotifyState.generated.h"

/** 物品动作到达释放帧时通知角色 由角色核对正在使用的实例 */
UCLASS(meta = (DisplayName = "角色物品ReleaseUse"))
class ABBB_EVAC_API UBBBCharacterItemReleaseUseLogicAnimNotifyState final : public UAnimNotifyState
{
    GENERATED_BODY()
public:
    virtual void NotifyBegin(USkeletalMeshComponent *Mesh, UAnimSequenceBase *Animation, float Duration, const FAnimNotifyEventReference &Reference) override;

private:
};
