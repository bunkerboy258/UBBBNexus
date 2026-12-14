#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/States/BBBCharacterInteractionInputState.h"
/** 角色动画向当前装备贡献EndContact通知 */
struct FBBBCharacterInteractionEndContactLocalControlPacket final
{
    /** 通知开始时绑定的实际装备 */
    TArray<TWeakObjectPtr<ABBBEquipment>> Recipients;
    /** 与每个装备配对的动画通知实例标识 */
    TArray<int32> Tokens;

    /**
     * 按提交顺序追加本轮输入记录
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterInteractionEndContactLocalControlPacket &Other)
    {
        Recipients.Append(Other.Recipients);
        Tokens.Append(Other.Tokens);
    }

    /** @return 配对的数据是否合法 */
    bool IsValid() const
    {
        return !Recipients.IsEmpty() && Recipients.Num() == Tokens.Num()
            && !Tokens.ContainsByPredicate([](int32 Value)
            {
                return Value < 0;
            });
    }
    /** @param[in] 未使用的角色输入上下文 @return 通知对象和编号是否配对且编号非负 */
    bool CanApply(const FBBBCharacterInputContext &) const
    {
        return IsValid();
    }
    /** @param Context 角色输入上下文 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.InteractionInputs.EndContactRecipients.Append(Recipients);
        Context.InteractionInputs.EndContactTokens.Append(Tokens);
    }
};
