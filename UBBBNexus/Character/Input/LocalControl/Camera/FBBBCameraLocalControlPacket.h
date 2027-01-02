#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/**
 * 链接本地观察输出并提交切换边沿
 */
struct FBBBCameraLocalControlPacket final
{

    FVector Impulse = FVector::ZeroVector;
    TOptional<TWeakObjectPtr<ABBBPlayerCameraSystem>> Output;
    bool bToggle = false;

    /**
     * 保留本轮最后一次提交的值
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCameraLocalControlPacket &Other)
    {
        Impulse += Other.Impulse;
        if (Other.Output.IsSet())
        {
            Output = Other.Output;
        }
        bToggle = bToggle != Other.bToggle;
    }

    /** @return 包内容是否合法 */
    bool IsValid() const
    {
        return !Impulse.ContainsNaN();
    }

    /**
     * 检查本帧是否允许执行
     * @param Context	黑板上下文
     * @return 是否允许执行
     */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return true;
    }

    /**
     * 发布本地观察请求
     * @param Context	黑板上下文
     */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        if (Output.IsSet())
        {
            Context.Camera.Output = Output.GetValue();
        }
        if (!Impulse.IsZero())
        {
            Context.Camera.Impulse = Impulse;
            ++Context.Camera.ImpulseRevision;
        }
        if (bToggle)
        {
            ++Context.Camera.SwitchRevision;
        }
    }
};
