#pragma once
#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/DomainData/States/BBBCharacterAppearanceInputState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/** 保存整套外观的磨损程度 */
struct FBBBCharacterAppearanceWeatheringLocalControlPacket final
{
    /** 整体强度 */
    TArray<float> Values;

    /**
     * 按提交顺序追加本轮输入记录
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterAppearanceWeatheringLocalControlPacket &Other)
    {
        Values.Append(Other.Values);
    }

    /** @return 输入结构是否有效 */
    bool IsValid() const
    {
        if (Values.IsEmpty())
        {
            return false;
        }
        for (const float Value : Values)
        {
            if (!FMath::IsFinite(Value) || Value < 0.0f || Value > 1.0f)
            {
                return false;
            }
        }
        return true;
    }
    /** @param Context 角色输入上下文 @return 是否允许本路径消费 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return !Context.bIsMirror;
    }
    /** @param Context 角色输入上下文 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.AppearanceInputs.PendingWeathering.Append(Values);
    }
};
