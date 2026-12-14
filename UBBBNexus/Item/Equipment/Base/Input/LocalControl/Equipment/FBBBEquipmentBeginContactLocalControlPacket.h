#pragma once
#include "CoreMinimal.h"

/** 公共输入在提交时合并 具体实例在解析时检查并应用 */
template<typename TDerived = void>
struct FBBBEquipmentBeginContactLocalControlPacket
{
    /** 公共请求数据 由具体实例解释 */
    TArray<int32> Tokens;

    void Accumulate(const FBBBEquipmentBeginContactLocalControlPacket &Packet)
    {
        Tokens.Append(Packet.Tokens);
    }
};
