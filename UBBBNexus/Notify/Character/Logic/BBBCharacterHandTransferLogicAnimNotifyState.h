#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "BBBCharacterHandTransferLogicAnimNotifyState.generated.h"
/** 通知开始时换挂点 结束时解除动作占用 */
UCLASS(meta = (DisplayName = "BBB 收取装备交接"))
class ABBB_EVAC_API UBBBCharacterHandTransferLogicAnimNotifyState final : public UAnimNotifyState
{
    GENERATED_BODY()
public:
    /**
     * @param MeshComp	播放人物动画的网格
     * @param Animation	当前动画
     * @param TotalDuration	通知区间秒数 不控制恢复
     * @param Reference	通知执行上下文
     * @return 无
     */
    virtual void NotifyBegin(USkeletalMeshComponent *MeshComp, UAnimSequenceBase *Animation,
        float TotalDuration, const FAnimNotifyEventReference &Reference) override;

    /** @param MeshComp	角色网格 @param Animation	当前动画 @param Reference	通知上下文 @return 无 */
    virtual void NotifyEnd(USkeletalMeshComponent *MeshComp, UAnimSequenceBase *Animation,
        const FAnimNotifyEventReference &Reference) override;

private:
    /** 收取结束时只确认开始时记录的那次动作 */
    TMap<TWeakObjectPtr<USkeletalMeshComponent>, TMap<int32, uint64>> Actions;
};
