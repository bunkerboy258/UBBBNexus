#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/ParseSystem/DomainData/States/BBBLMGInputState.h"

/** 保留各类输入 直到解析处理器读取并清空 */
struct FBBBLMGParseDomainState final
{
    /** @return 等待解析的输入槽 */
    const FBBBLMGInputState &ReadLMGInputState() const
    {
        return InputState;
    }

private:
    friend class FBBBLMGParseProcessor;
    /** 等待本次解析的输入槽 */
    FBBBLMGInputState InputState;
};
