#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/DomainData/States/BBBRifleInputState.h"

/** 持有待解析的固定槽位. 提交和消费都通过解析处理器完成. */
struct FBBBRifleParseDomainState final
{
    /** @return 等待解析的输入槽 */
    const FBBBRifleInputState &ReadRifleInputState() const
    {
        return InputState;
    }

private:
    friend class ABBBRifleEquipment;
    friend class FBBBRifleParseProcessor;
    /** 等待本次解析的输入槽 */
    FBBBRifleInputState InputState;
};
