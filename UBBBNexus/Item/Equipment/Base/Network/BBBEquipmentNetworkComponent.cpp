#include "BBBWork/UBBBNexus/Item/Equipment/Base/Network/BBBEquipmentNetworkComponent.h"

#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "Net/UnrealNetwork.h"

UBBBEquipmentNetworkComponent::UBBBEquipmentNetworkComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}

void UBBBEquipmentNetworkComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UBBBEquipmentNetworkComponent, Messages, COND_SimulatedOnly);
}

void UBBBEquipmentNetworkComponent::StoreMessage(
    FBBBEquipmentNetworkMessage Message, TArray<FBBBEquipmentNetworkMessage> &Destination)
{
    Destination.RemoveAll([&Message](const auto &Existing)
    {
        return Existing.Generation < Message.Generation;
    });
    auto *Existing = Destination.FindByPredicate([&Message](const auto &Value)
    {
        return Value.Generation == Message.Generation && Value.Kind == Message.Kind;
    });
    // 同一轮持有的同一种消息只保留较新的版本 不用把中间每次变化都存下来
    if (Existing)
    {
        if (Message.Revision > Existing->Revision) *Existing = MoveTemp(Message);
        return;
    }
    if (Destination.IsEmpty() || Destination[0].Generation <= Message.Generation)
    {
        Destination.Add(MoveTemp(Message));
    }
}

bool UBBBEquipmentNetworkComponent::PublishMessage(const uint8 Kind, TArray<uint8> Data)
{
    auto *Equipment = Cast<ABBBEquipment>(GetOwner());
    auto *Character = Equipment ? Cast<ABBBCharacter>(Equipment->GetOwner()) : nullptr;
    if (!Character || Character->GetHeldEquipment() != Equipment
        || Kind >= 8 || Data.IsEmpty() || Data.Num() > 32)
    {
        return false;
    }

    auto *Carrier = Character->GetEquipmentNetworkComponent();
    if (!Carrier)
    {
        return false;
    }

    const uint64 Generation = Character->GetItemGeneration();
    if (Generation == 0)
    {
        return false;
    }

    // 换了装备要重新记发送进度 即使两件物品的型号相同也不能沿用
    if (Carrier->PublishedGeneration != Generation)
    {
        Carrier->PublishedGeneration = Generation;
        Carrier->PublishedRevision = 0;
        Carrier->Messages.Reset();
    }

    FBBBEquipmentNetworkMessage Message;
    Message.EquipmentId = Equipment->GetEquipmentId();
    Message.Generation = Generation;
    Message.Revision = ++Carrier->PublishedRevision;
    Message.Kind = Kind;
    Message.Data = MoveTemp(Data);

    if (Character->HasNetworkAuthority())
    {
        StoreMessage(MoveTemp(Message), Carrier->Messages);
        Character->ForceNetUpdate();
        return true;
    }

    Carrier->ServerSubmitMessage(MoveTemp(Message));
    return true;
}

void UBBBEquipmentNetworkComponent::ServerSubmitMessage_Implementation(FBBBEquipmentNetworkMessage Message)
{
    auto *Character = Cast<ABBBCharacter>(GetOwner());
    if (!Character || !Character->HasAuthority() || Message.EquipmentId.IsNone()
        || Message.Generation == 0 || Message.Revision == 0 || Message.Kind >= 8
        || Message.Data.IsEmpty() || Message.Data.Num() > 32
        || Message.Generation < Character->GetItemGeneration())
    {
        return;
    }

    StoreMessage(MoveTemp(Message), RemoteMessages);
    DeliverPending();
}

void UBBBEquipmentNetworkComponent::OnRep_Messages()
{
    DeliverPending();
}

void UBBBEquipmentNetworkComponent::DeliverPending()
{
    auto *Character = Cast<ABBBCharacter>(GetOwner());
    ABBBEquipment *Equipment = Character ? Character->GetHeldEquipment() : nullptr;
    // 消息和装备的挂接不一定同时到 角色还没拿到对应实例时留待下次投递
    if (!Character || !Character->IsNetworkMirror()
        || !IsValid(Equipment) || !Equipment->IsInitialized())
    {
        return;
    }

    UBBBEquipmentNetworkComponent *Protocol = Equipment->GetNetworkComponent();
    if (!Protocol)
    {
        return;
    }

    const uint64 Generation = Character->GetItemGeneration();
    if (DeliveredGeneration != Generation)
    {
        DeliveredGeneration = Generation;
        DeliveredRevisions.Reset();
    }

    const bool bRemoteMessage = Character->HasNetworkAuthority();
    // 只排序本次投递副本 保持复制数组的元素位置不变
    const auto &Source = bRemoteMessage ? RemoteMessages : Messages;
    TArray<FBBBEquipmentNetworkMessage> Pending = Source;
    Pending.Sort([](const auto &A, const auto &B)
    {
        return A.Revision < B.Revision;
    });

    for (const auto &Message : Pending)
    {
        // 先核对装备和持有轮次 再按消息类型检查是否已经读过这一版
        if (Message.Generation != Generation
            || Message.EquipmentId != Equipment->GetEquipmentId()
            || Message.Revision <= DeliveredRevisions.FindRef(Message.Kind))
        {
            continue;
        }

        bool bDelivered = false;
        if (Message.Kind == 7)
        {
            if (Message.Data.Num() == 1 && Message.Data[0] <= 1)
            {
                if (bRemoteMessage) Equipment->SubmitInput(FBBBEquipmentVisibilityRemoteMessagePacket<>{{Message.Data[0] != 0}, {Message.Revision}});
                else Equipment->SubmitInput(FBBBEquipmentVisibilityAuthorityFactPacket<>{{Message.Data[0] != 0}, {Message.Revision}});
                bDelivered = true;
            }
        }
        else bDelivered = Protocol->ReceiveMessage(Message.Kind, Message.Data, Message.Revision, bRemoteMessage);
        if (!bDelivered) continue;
        // 具体装备接收成功以后才更新记录
        DeliveredRevisions.Add(Message.Kind, Message.Revision);
    }
}

bool UBBBEquipmentNetworkComponent::ReceiveMessage(
    uint8 Kind, const TArray<uint8> &Data, uint64 Revision, bool bRemoteMessage)
{
    return false;
}

bool UBBBEquipmentNetworkComponent::PublishVisibility(bool bHide)
{
    return PublishMessage(7, {uint8(bHide ? 1 : 0)});
}
