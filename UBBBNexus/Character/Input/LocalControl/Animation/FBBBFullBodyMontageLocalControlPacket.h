#pragma once

#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterAnimationMontageState.h"

#include "CoreMinimal.h"

#include "FBBBFullBodyMontageLocalControlPacket.generated.h"

class UAnimMontage;
struct FBBBCharacterInputContext;

/** FullBody 固定槽位的蒙太奇贡献 */
USTRUCT(BlueprintType)
struct FBBBFullBodyMontageLocalControlPacket final
{
    GENERATED_BODY()
    /** 待播放蒙太奇 空引用表示清除此槽 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "动画")
    TObjectPtr<UAnimMontage> Montage = nullptr;

    /**
     * 保留本轮最后一次提交的值
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBFullBodyMontageLocalControlPacket &Other)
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
        Context.AnimationMontageState.FullBodyMontageRequest = Montage.Get();
        Context.AnimationMontageState.bFullBodyMontageRequestPending = true;
    }
};
