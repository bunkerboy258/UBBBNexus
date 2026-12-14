#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ParseSystem/DomainData/States/BBBSniperInputState.h"

/** 保留各类输入 直到解析处理器读取并清空 */
struct FBBBSniperParseDomainState final
{
    /** @return 等待解析的输入槽 */
    const FBBBSniperInputState &ReadSniperInputState() const
    {
        return InputState;
    }

private:
    friend class FBBBSniperParseProcessor;
    /** 等待本次解析的输入槽 */
    FBBBSniperInputState InputState;
};
