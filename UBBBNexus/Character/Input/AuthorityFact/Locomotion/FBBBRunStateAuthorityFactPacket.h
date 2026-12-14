#pragma once

#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

#include "CoreMinimal.h"

struct FBBBCharacterInputContext;

/** 镜像角色接收的当前跑步状态 */
struct FBBBRunStateAuthorityFactPacket final
{
    /** 是否正在跑步 */
    bool bRun = false;

    /** 是否正在冲刺 */
    bool bSprint = false;

    /**
     * 保留本轮最后一次提交的值
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBRunStateAuthorityFactPacket &Other)
    {
        *this = Other;
    }

    /** @return 包内容是否合法 */
    bool IsValid() const
    {
        return true;
    }

    /** @param Context	本次输入上下文 @return 是否允许应用 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return true;
    }

    /** @param Context	本次输入上下文 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.Locomotion.bRun = bRun;
        Context.Locomotion.bSprint = bSprint;
    }
};
