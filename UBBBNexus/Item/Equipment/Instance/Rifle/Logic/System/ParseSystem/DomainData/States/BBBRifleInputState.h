#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/BBBEquipmentInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Fire/FBBBRifleFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Reload/FBBBRifleReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Reload/FBBBRifleReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Fire/FBBBRifleFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Reload/FBBBRifleReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Reload/FBBBRifleReloadEndAuthorityFactPacket.h"

/** 公共槽位由基类声明. 这里只列本实例独有的输入. */
struct FBBBRifleInputState final : public FBBBEquipmentInputState
{
    TBBBEquipmentInputSlot<FBBBRifleFireRemoteMessagePacket> RemoteFire;
    TBBBEquipmentInputSlot<FBBBRifleReloadStartRemoteMessagePacket> RemoteReloadStart;
    TBBBEquipmentInputSlot<FBBBRifleReloadEndRemoteMessagePacket> RemoteReloadEnd;
    TBBBEquipmentInputSlot<FBBBRifleFireAuthorityFactPacket> AuthorityFire;
    TBBBEquipmentInputSlot<FBBBRifleReloadStartAuthorityFactPacket> AuthorityReloadStart;
    TBBBEquipmentInputSlot<FBBBRifleReloadEndAuthorityFactPacket> AuthorityReloadEnd;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBRifleFireRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBRifleInputState::RemoteFire;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBRifleReloadStartRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBRifleInputState::RemoteReloadStart;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBRifleReloadEndRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBRifleInputState::RemoteReloadEnd;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBRifleFireAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBRifleInputState::AuthorityFire;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBRifleReloadStartAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBRifleInputState::AuthorityReloadStart;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBRifleReloadEndAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBRifleInputState::AuthorityReloadEnd;
};
