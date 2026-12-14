#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ParseSystem/DomainData/States/BBBRevolverInputState.h"

/** 保留各类输入 直到解析处理器读取并清空 */
struct FBBBRevolverParseDomainState final
{
    /** @return 等待解析的输入槽 */
    const FBBBRevolverInputState &ReadRevolverInputState() const
    {
        return InputState;
    }

private:
    friend class FBBBRevolverParseProcessor;
    /** 等待本次解析的输入槽 */
    FBBBRevolverInputState InputState;
};
