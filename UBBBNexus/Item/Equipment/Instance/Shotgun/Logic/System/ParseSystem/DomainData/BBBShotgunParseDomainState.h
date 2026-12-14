#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ParseSystem/DomainData/States/BBBShotgunInputState.h"

/** 保留各类输入 直到解析处理器读取并清空 */
struct FBBBShotgunParseDomainState final
{
    /** @return 等待解析的输入槽 */
    const FBBBShotgunInputState &ReadShotgunInputState() const
    {
        return InputState;
    }

private:
    friend class ABBBShotgunEquipment;
    friend class FBBBShotgunParseProcessor;
    /** 等待本次解析的输入槽 */
    FBBBShotgunInputState InputState;
};
