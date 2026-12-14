#pragma once
#include "CoreMinimal.h"

struct FBBBEquipmentInputState;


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

    /** 只检查公共字段的格式. 实例的许可由具体包判断. */
    bool IsValid() const
    {
        return !Tokens.IsEmpty() && !Tokens.ContainsByPredicate([](int32 Token) { return Token < 0; });
    }

    /** 公共包不能直接写入实例的动作状态. */
    bool CanApply(const FBBBEquipmentInputState &) const
    {
        return false;
    }

    /** 由具体包的 Apply 写入黑板. 公共包不重复写入. */
    void Apply(FBBBEquipmentInputState &) const
    {
    }
};
