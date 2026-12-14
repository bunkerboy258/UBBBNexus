#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Network/BBBRifleNetworkComponent.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Fire/FBBBRifleFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Reload/FBBBRifleReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Reload/FBBBRifleReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Fire/FBBBRifleFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Reload/FBBBRifleReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Reload/FBBBRifleReloadEndAuthorityFactPacket.h"

UBBBRifleNetworkComponent::UBBBRifleNetworkComponent()
{
    SetIsReplicatedByDefault(false);
}

//// 发送. 记录动作序号和结束结果 由公共消息通道处理发送方向

bool UBBBRifleNetworkComponent::PublishFire(int32 Sequence)
{
    TArray<uint8> Data;
    FMemoryWriter Writer(Data);
    Writer << Sequence;
    return PublishMessage(0, MoveTemp(Data));
}

bool UBBBRifleNetworkComponent::PublishReloadStart(int32 Sequence)
{
    TArray<uint8> Data;
    FMemoryWriter Writer(Data);
    Writer << Sequence;
    return PublishMessage(1, MoveTemp(Data));
}

bool UBBBRifleNetworkComponent::PublishReloadEnd(int32 Sequence, const bool bCompleted)
{
    TArray<uint8> Data;
    FMemoryWriter Writer(Data);
    Writer << Sequence;
    uint8 Completed = bCompleted ? 1 : 0;
    Writer << Completed;
    return PublishMessage(2, MoveTemp(Data));
}

//// 接收. 先检查消息长度和字段范围 再区分控制端上报与权威端下发

bool UBBBRifleNetworkComponent::ReceiveMessage(
    const uint8 Kind, const TArray<uint8> &Data, const uint64 Revision, const bool bRemoteMessage)
{
    auto *Equipment = Cast<ABBBRifleEquipment>(GetOwner());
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

    // 这里只提交输入包. 新旧版本的取舍留给解析阶段.
    if (Kind == 0)
    {
        if (bRemoteMessage)
        {
            Equipment->SubmitInput(FBBBRifleFireRemoteMessagePacket{{Sequence}, {Revision}});
            return true;
        }

        Equipment->SubmitInput(FBBBRifleFireAuthorityFactPacket{{Sequence}, {Revision}});

        return true;
    }

    if (Kind == 1)
    {
        if (bRemoteMessage)
        {
            Equipment->SubmitInput(FBBBRifleReloadStartRemoteMessagePacket{{Sequence}, {Revision}});
            return true;
        }

        Equipment->SubmitInput(FBBBRifleReloadStartAuthorityFactPacket{{Sequence}, {Revision}});

        return true;
    }

    if (Kind == 2)
    {
        if (bRemoteMessage)
        {
            Equipment->SubmitInput(FBBBRifleReloadEndRemoteMessagePacket{{Sequence}, {Revision}, {Completed != 0}});
            return true;
        }

        Equipment->SubmitInput(FBBBRifleReloadEndAuthorityFactPacket{{Sequence}, {Revision}, {Completed != 0}});

        return true;
    }

    return false;
}
