#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ParseSystem/DomainData/States/BBBMeleeInputState.h"
/** 保留各类输入 直到解析处理器读取并清空 */
struct FBBBMeleeParseDomainState final
{
    /** @return Parse领域的Input状态 */
    const FBBBMeleeInputState &ReadMeleeInputState() const
    {
        return InputState;
    }
private:
    friend class ABBBMeleeEquipment;
    friend class FBBBMeleeParseProcessor;
    /** Input状态 */
    FBBBMeleeInputState InputState;
};
