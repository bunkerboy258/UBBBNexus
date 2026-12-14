#pragma once
#include "CoreMinimal.h"

/** 公共输入在提交时合并 具体实例在解析时检查并应用 */
template<typename TDerived = void>
struct FBBBEquipmentInterruptReloadLocalControlPacket
{

    void Accumulate(const FBBBEquipmentInterruptReloadLocalControlPacket &)
    {
    }
};
