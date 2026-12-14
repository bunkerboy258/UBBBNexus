#pragma once

#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterAnimationMontageState.h"

#include "CoreMinimal.h"

class UAnimMontage;
struct FBBBCharacterInputContext;

/** UpperBodyAdditive 固定槽位的蒙太奇贡献 */
struct FBBBUpperBodyAdditiveMontageLocalControlPacket final
{
    /** 待播放蒙太奇 空引用表示清除此槽 */
    TObjectPtr<UAnimMontage> Montage = nullptr;

    /**
     * 保留本轮最后一次提交的值
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBUpperBodyAdditiveMontageLocalControlPacket &Other)
    {
        *this = Other;
    }

    /** @return 输入是否有效 */
    bool IsValid() const
    {
        return true;
    }

    /** @param Context	角色解析上下文 @return 是否允许贡献到固定槽位 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return !Montage || Context.Life.Phase == EBBBCharacterLifePhase::Alive;
    }

    /** @param Context	角色解析上下文 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.AnimationMontageState.UpperBodyAdditiveMontageRequest = Montage.Get();
        Context.AnimationMontageState.bUpperBodyAdditiveMontageRequestPending = true;
    }
};
