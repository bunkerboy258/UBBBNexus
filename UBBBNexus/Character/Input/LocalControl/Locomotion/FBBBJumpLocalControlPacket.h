#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/**
 * 跳跃请求只记录本轮是否按下. 移动系统读取控制状态后决定是否调用 Character.Jump().
 */
struct FBBBJumpLocalControlPacket final
{
    /**
     * 无字段请求重复提交只需激活同一槽位
     * @param Other	本次提交的请求
     * @return 无
     */
    void Accumulate(const FBBBJumpLocalControlPacket &Other)
    {
    }

    /** @return 包内容是否合法 */
    bool IsValid() const
    {
        return true;
    }

    /**
     * 角色允许行动且本轮未开始救援时才接受请求
     * @param Context	黑板上下文
     * @return 是否允许执行
     */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return (Context.Life.bActionsAllowed && !Context.RescueInputs.bBegin);
    }

    /**
     * 将跳跃意图写入黑板的 ControlState
     * @param Context	黑板上下文
     * @return 无
     */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.Control.bJump = true;
    }
};
