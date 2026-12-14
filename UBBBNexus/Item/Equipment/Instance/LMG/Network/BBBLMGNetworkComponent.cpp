#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Network/BBBLMGNetworkComponent.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/BBBLMGEquipment.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/RemoteMessage/Fire/FBBBLMGFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/RemoteMessage/Reload/FBBBLMGReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/RemoteMessage/Reload/FBBBLMGReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/AuthorityFact/Fire/FBBBLMGFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/AuthorityFact/Reload/FBBBLMGReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/AuthorityFact/Reload/FBBBLMGReloadEndAuthorityFactPacket.h"

UBBBLMGNetworkComponent::UBBBLMGNetworkComponent()
{
    SetIsReplicatedByDefault(false);
}

bool UBBBLMGNetworkComponent::PublishFire(int32 Sequence)
{
    TArray<uint8> Data;
    FMemoryWriter Writer(Data);
    Writer << Sequence;
    return PublishMessage(0, MoveTemp(Data));
}

bool UBBBLMGNetworkComponent::PublishReloadStart(int32 Sequence)
{
    TArray<uint8> Data;
    FMemoryWriter Writer(Data);
    Writer << Sequence;
    return PublishMessage(1, MoveTemp(Data));
}

bool UBBBLMGNetworkComponent::PublishReloadEnd(int32 Sequence, const bool bCompleted)
{
    TArray<uint8> Data;
    FMemoryWriter Writer(Data);
    Writer << Sequence;
    uint8 Completed = bCompleted ? 1 : 0;
    Writer << Completed;
    return PublishMessage(2, MoveTemp(Data));
}

bool UBBBLMGNetworkComponent::ReceiveMessage(
    const uint8 Kind, const TArray<uint8> &Data, const uint64 Revision, const bool bRemoteMessage)
{
    auto *Equipment = Cast<ABBBLMGEquipment>(GetOwner());
    const int32 ExpectedSize = sizeof(int32) + (Kind == 2 ? sizeof(uint8) : 0);
    if (!Equipment || Kind >= 3 || Data.Num() != ExpectedSize)
    {
        return false;
    }

    int32 Sequence = 0;
    uint8 Completed = 0;
    FMemoryReader Reader(Data);
    Reader << Sequence;
    if (Kind == 2)
    {
        Reader << Completed;
    }
    // 先确认这条消息读完整了 再按消息种类构造对应的输入包
    if (Reader.IsError() || Sequence < 0 || Completed > 1)
    {
        return false;
    }

    if (Kind == 0)
    {
        if (bRemoteMessage)
        {
            Equipment->SubmitInput(FBBBLMGFireRemoteMessagePacket{{Sequence}, {Revision}});
            return true;
        }

        Equipment->SubmitInput(FBBBLMGFireAuthorityFactPacket{{Sequence}, {Revision}});

        return true;
    }

    if (Kind == 1)
    {
        if (bRemoteMessage)
        {
            Equipment->SubmitInput(FBBBLMGReloadStartRemoteMessagePacket{{Sequence}, {Revision}});
            return true;
        }

        Equipment->SubmitInput(FBBBLMGReloadStartAuthorityFactPacket{{Sequence}, {Revision}});

        return true;
    }

    if (Kind == 2)
    {
        if (bRemoteMessage)
        {
            Equipment->SubmitInput(FBBBLMGReloadEndRemoteMessagePacket{{Sequence}, {Revision}, {Completed != 0}});
            return true;
        }

        Equipment->SubmitInput(FBBBLMGReloadEndAuthorityFactPacket{{Sequence}, {Revision}, {Completed != 0}});

        return true;
    }

    return false;
}
