#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/ParseSystem/DomainData/States/BBBPistolInputState.h"

/** 保留各类输入 直到解析处理器读取并清空 */
struct FBBBPistolParseDomainState final
{
    /** @return 等待解析的输入槽 */
    const FBBBPistolInputState &ReadPistolInputState() const
    {
        return InputState;
    }

private:
    friend class FBBBPistolParseProcessor;
    /** 等待本次解析的输入槽 */
    FBBBPistolInputState InputState;
};
