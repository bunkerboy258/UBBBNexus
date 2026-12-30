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

bool UBBBRifleNetworkComponent::PublishFire(int32 Sequence, bool bAimed, double Time)
{
    TArray<uint8> Data;
    FMemoryWriter Writer(Data);
    Writer << Sequence;
    uint8 Aim = bAimed ? 1 : 0;
    Writer << Aim << Time;
    return PublishMessage(0, MoveTemp(Data));
}

bool UBBBRifleNetworkComponent::PublishReloadStart(int32 Sequence, uint8 Pose, double Time, bool bInserted)
{
    TArray<uint8> Data;
    FMemoryWriter Writer(Data);
    Writer << Sequence;
    uint8 Inserted = bInserted ? 1 : 0;
    Writer << Pose << Time << Inserted;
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
    const int32 ExpectedSize = sizeof(int32) + sizeof(uint8)
        + (Kind == 2 ? 0 : sizeof(double)) + (Kind == 1 ? sizeof(uint8) : 0);
    if (!Equipment || Kind >= 3 || Data.Num() != ExpectedSize)
    {
        return false;
    }

    int32 Sequence = 0;
    uint8 Completed = 0;
    FMemoryReader Reader(Data);
    Reader << Sequence;
    uint8 Pose = 0;
    uint8 Aimed = 0;
    uint8 Inserted = 0;
    double Time = 0.0;
    if (Kind == 0)
    {
        Reader << Aimed << Time;
    }
    if (Kind == 1)
    {
        Reader << Pose << Time << Inserted;
    }
    if (Kind == 2)
    {
        Reader << Completed;
    }
    // 先确认这条消息读完整了 再按消息种类构造对应的输入包
    if (Reader.IsError() || Sequence < 0 || Completed > 1 || Inserted > 1 || Pose >= 4 || Aimed > 1 || !FMath::IsFinite(Time))
    {
        return false;
    }

    // 这里只提交输入包. 新旧版本的取舍留给解析阶段.
    if (Kind == 0)
    {
        if (bRemoteMessage)
        {
            Equipment->SubmitInput(FBBBRifleFireRemoteMessagePacket{{Sequence}, {Revision}, {Aimed != 0}, {Time}});
            return true;
        }

        Equipment->SubmitInput(FBBBRifleFireAuthorityFactPacket{{Sequence}, {Revision}, {Aimed != 0}, {Time}});

        return true;
    }

    if (Kind == 1)
    {
        if (bRemoteMessage)
        {
            Equipment->SubmitInput(FBBBRifleReloadStartRemoteMessagePacket{{Sequence}, {Revision}, {Pose}, {Time}, {Inserted != 0}});
            return true;
        }

        Equipment->SubmitInput(FBBBRifleReloadStartAuthorityFactPacket{{Sequence}, {Revision}, {Pose}, {Time}, {Inserted != 0}});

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
