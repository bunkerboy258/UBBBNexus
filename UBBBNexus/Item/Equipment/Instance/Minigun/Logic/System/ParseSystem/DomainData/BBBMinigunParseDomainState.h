#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ParseSystem/DomainData/States/BBBMinigunInputState.h"

/** 保留各类输入 直到解析处理器读取并清空 */
struct FBBBMinigunParseDomainState final
{
    /** @return 等待解析的输入槽 */
    const FBBBMinigunInputState &ReadMinigunInputState() const
    {
        return InputState;
    }

private:
    friend class ABBBMinigunEquipment;
    friend class FBBBMinigunParseProcessor;
    /** 等待本次解析的输入槽 */
    FBBBMinigunInputState InputState;
};
