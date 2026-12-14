#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/DomainData/States/BBBRifleInputState.h"

/** 保留各类输入 直到解析处理器读取并清空 */
struct FBBBRifleParseDomainState final
{
    /** @return 等待解析的输入槽 */
    const FBBBRifleInputState &ReadRifleInputState() const
    {
        return InputState;
    }

private:
    friend class FBBBRifleParseProcessor;
    /** 等待本次解析的输入槽 */
    FBBBRifleInputState InputState;
};
