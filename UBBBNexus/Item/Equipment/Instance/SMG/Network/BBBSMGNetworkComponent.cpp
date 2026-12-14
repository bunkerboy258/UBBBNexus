#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Network/BBBSMGNetworkComponent.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/BBBSMGEquipment.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/RemoteMessage/Fire/FBBBSMGFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/RemoteMessage/Reload/FBBBSMGReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/RemoteMessage/Reload/FBBBSMGReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/AuthorityFact/Fire/FBBBSMGFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/AuthorityFact/Reload/FBBBSMGReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/AuthorityFact/Reload/FBBBSMGReloadEndAuthorityFactPacket.h"

UBBBSMGNetworkComponent::UBBBSMGNetworkComponent()
{
    SetIsReplicatedByDefault(false);
}

bool UBBBSMGNetworkComponent::PublishFire(int32 Sequence)
{
    TArray<uint8> Data;
    FMemoryWriter Writer(Data);
    Writer << Sequence;
    return PublishMessage(0, MoveTemp(Data));
}

bool UBBBSMGNetworkComponent::PublishReloadStart(int32 Sequence)
{
    TArray<uint8> Data;
    FMemoryWriter Writer(Data);
    Writer << Sequence;
    return PublishMessage(1, MoveTemp(Data));
}

bool UBBBSMGNetworkComponent::PublishReloadEnd(int32 Sequence, const bool bCompleted)
{
    TArray<uint8> Data;
    FMemoryWriter Writer(Data);
    Writer << Sequence;
    uint8 Completed = bCompleted ? 1 : 0;
    Writer << Completed;
    return PublishMessage(2, MoveTemp(Data));
}

bool UBBBSMGNetworkComponent::ReceiveMessage(
    const uint8 Kind, const TArray<uint8> &Data, const uint64 Revision, const bool bRemoteMessage)
{
    auto *Equipment = Cast<ABBBSMGEquipment>(GetOwner());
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
            Equipment->SubmitInput(FBBBSMGFireRemoteMessagePacket{{Sequence}, {Revision}});
            return true;
        }

        Equipment->SubmitInput(FBBBSMGFireAuthorityFactPacket{{Sequence}, {Revision}});

        return true;
    }

    if (Kind == 1)
    {
        if (bRemoteMessage)
        {
            Equipment->SubmitInput(FBBBSMGReloadStartRemoteMessagePacket{{Sequence}, {Revision}});
            return true;
        }

        Equipment->SubmitInput(FBBBSMGReloadStartAuthorityFactPacket{{Sequence}, {Revision}});

        return true;
    }

    if (Kind == 2)
    {
        if (bRemoteMessage)
        {
            Equipment->SubmitInput(FBBBSMGReloadEndRemoteMessagePacket{{Sequence}, {Revision}, {Completed != 0}});
            return true;
        }

        Equipment->SubmitInput(FBBBSMGReloadEndAuthorityFactPacket{{Sequence}, {Revision}, {Completed != 0}});

        return true;
    }

    return false;
}
