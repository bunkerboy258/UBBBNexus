#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterInteractionInputProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Base/BBBConsumable.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Base/Input/LocalControl/Use/FBBBConsumablePrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Base/Input/LocalControl/Use/FBBBConsumableFinishLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/Context/BBBCharacterInteractionUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentEndContactLocalControlPacket.h"

void FBBBCharacterInteractionInputProcessor::Update(FBBBCharacterInteractionUpdateContext &Context) const
{
    // 角色输入包在 Apply 中把请求写入交互黑板. 这里直接引用原状态以便转交后清理.
    // 通用请求以本轮实际持有的装备为接收者. 具体响应由装备解析自己的输入包时决定.
    auto &State = Context.RuntimeData.Interaction.InteractionInputState;
    // 获取当前的武器
    auto *Equipment = Context.Character.GetHandAction().IsActive() ? nullptr : Context.Character.GetHeldEquipment();

    // bPrimary 表示本轮收到主行为请求. PrimaryPressCount 只统计新按下的次数.
    // 例如持续按住时本轮可能没有新按下. 此时次数为 0 仍要提交请求.
    if (State.bPrimary && Equipment)
    {
        Equipment->SubmitInput(FBBBEquipmentPrimaryLocalControlPacket<>{State.PrimaryPressCount});
    }

    // 次行为只表示请求发生过. 同一轮重复请求共用一个标记 因此只提交一次空包.
    if (State.bSecondary && Equipment)
    {
        Equipment->SubmitInput(FBBBEquipmentSecondaryLocalControlPacket<>{});
    }

    // 即使当前空手也要清除本轮请求. 否则下一轮刚换上的装备会收到旧输入.
    State.bPrimary = false;
    State.PrimaryPressCount = 0;
    State.bSecondary = false;

    // 动画通知在产生时已经指定接收者. 每组 Recipients 和 Tokens 用相同下标配对.
    // 按动作开始 动作结束 接触开始 接触结束分组处理. 每组内部按记录顺序转交.
    // 动作开始时把实例标识交给原接收者. 弱引用失效或角色已换手时跳过该条通知.
    for (int32 Index = 0; Index < State.BeginActionRecipients.Num(); ++Index)
    {
        ABBBEquipment *Recipient = State.BeginActionRecipients[Index].Get();
        if (Recipient && Recipient == Context.Character.GetHeldEquipment())
        {
            // 从角色侧批量记录中取出当前这一条. 双层花括号用单个标识初始化包内的标识数组.
            Recipient->SubmitInput(FBBBEquipmentBeginActionLocalControlPacket<>{{State.BeginActionTokens[Index]}});
        }
    }

    // 每组处理完都同时清空接收者和标识. 被跳过的通知也不留到下轮重试.
    State.BeginActionRecipients.Reset();
    State.BeginActionTokens.Reset();

    // 动作结束有自己的接收者和标识. 开始通知可能在更早的帧就已处理.
    for (int32 Index = 0; Index < State.EndActionRecipients.Num(); ++Index)
    {
        ABBBEquipment *Recipient = State.EndActionRecipients[Index].Get();
        if (Recipient && Recipient == Context.Character.GetHeldEquipment())
        {
            Recipient->SubmitInput(FBBBEquipmentEndActionLocalControlPacket<>{{State.EndActionTokens[Index]}});
        }
    }
    State.EndActionRecipients.Reset();
    State.EndActionTokens.Reset();

    // 接触开始单独记录. 只有通知指定的装备仍在手中时才向它提交对应的实例标识.
    for (int32 Index = 0; Index < State.BeginContactRecipients.Num(); ++Index)
    {
        ABBBEquipment *Recipient = State.BeginContactRecipients[Index].Get();
        if (Recipient && Recipient == Context.Character.GetHeldEquipment())
        {
            Recipient->SubmitInput(FBBBEquipmentBeginContactLocalControlPacket<>{{State.BeginContactTokens[Index]}});
        }
    }
    State.BeginContactRecipients.Reset();
    State.BeginContactTokens.Reset();

    // 接触结束同样核对原接收者. 如果期间更换了装备 就丢弃旧通知而不转给新装备.
    for (int32 Index = 0; Index < State.EndContactRecipients.Num(); ++Index)
    {
        ABBBEquipment *Recipient = State.EndContactRecipients[Index].Get();
        if (Recipient && Recipient == Context.Character.GetHeldEquipment())
        {
            Recipient->SubmitInput(FBBBEquipmentEndContactLocalControlPacket<>{{State.EndContactTokens[Index]}});
        }
    }
    State.EndContactRecipients.Reset();
    State.EndContactTokens.Reset();

}
