#pragma once
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "BBBCharacterEquipmentContactWindowLogicAnimNotifyState.generated.h"
class ABBBEquipment;
/** 只在动画指定的区间通知角色开始或结束接触检测 */
UCLASS(meta = (DisplayName = "装备伤害窗口"))
class ABBB_EVAC_API UBBBCharacterEquipmentContactWindowLogicAnimNotifyState final : public UAnimNotifyState
{
    GENERATED_BODY()
public:
    virtual void NotifyBegin(USkeletalMeshComponent *MeshComp, UAnimSequenceBase *Animation,
        float TotalDuration, const FAnimNotifyEventReference &Reference) override;
    virtual void NotifyEnd(USkeletalMeshComponent *MeshComp, UAnimSequenceBase *Animation,
        const FAnimNotifyEventReference &Reference) override;
private:
    /** 每个播放实例在通知开始时绑定的装备目标 */
    TMap<TWeakObjectPtr<USkeletalMeshComponent>, TMap<int32, TWeakObjectPtr<ABBBEquipment>>> Recipients;
};
