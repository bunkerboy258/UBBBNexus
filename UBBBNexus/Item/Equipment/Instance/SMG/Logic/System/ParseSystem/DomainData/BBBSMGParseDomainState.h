#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/ParseSystem/DomainData/States/BBBSMGInputState.h"

/** 保留各类输入 直到解析处理器读取并清空 */
struct FBBBSMGParseDomainState final
{
    /** @return 等待解析的输入槽 */
    const FBBBSMGInputState &ReadSMGInputState() const
    {
        return InputState;
    }

private:
    friend class FBBBSMGParseProcessor;
    /** 等待本次解析的输入槽 */
    FBBBSMGInputState InputState;
};
