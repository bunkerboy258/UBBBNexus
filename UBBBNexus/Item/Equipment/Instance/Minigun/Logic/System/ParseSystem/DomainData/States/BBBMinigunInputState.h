#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/BBBEquipmentInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/RemoteMessage/Fire/FBBBMinigunSpinRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Fire/FBBBMinigunSpinAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/RemoteMessage/Fire/FBBBMinigunFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/RemoteMessage/Reload/FBBBMinigunReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/RemoteMessage/Reload/FBBBMinigunReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Fire/FBBBMinigunFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Reload/FBBBMinigunReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Reload/FBBBMinigunReloadEndAuthorityFactPacket.h"

/** 公共槽位由基类声明. 这里只列本实例独有的输入. */
struct FBBBMinigunInputState final : public FBBBEquipmentInputState
{
    TBBBEquipmentInputSlot<FBBBMinigunSpinRemoteMessagePacket> RemoteSpin;
    TBBBEquipmentInputSlot<FBBBMinigunSpinAuthorityFactPacket> AuthoritySpin;
    TBBBEquipmentInputSlot<FBBBMinigunFireRemoteMessagePacket> RemoteFire;
    TBBBEquipmentInputSlot<FBBBMinigunReloadStartRemoteMessagePacket> RemoteReloadStart;
    TBBBEquipmentInputSlot<FBBBMinigunReloadEndRemoteMessagePacket> RemoteReloadEnd;
    TBBBEquipmentInputSlot<FBBBMinigunFireAuthorityFactPacket> AuthorityFire;
    TBBBEquipmentInputSlot<FBBBMinigunReloadStartAuthorityFactPacket> AuthorityReloadStart;
    TBBBEquipmentInputSlot<FBBBMinigunReloadEndAuthorityFactPacket> AuthorityReloadEnd;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMinigunSpinRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBMinigunInputState::RemoteSpin;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMinigunSpinAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBMinigunInputState::AuthoritySpin;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMinigunFireRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBMinigunInputState::RemoteFire;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMinigunReloadStartRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBMinigunInputState::RemoteReloadStart;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMinigunReloadEndRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBMinigunInputState::RemoteReloadEnd;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMinigunFireAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBMinigunInputState::AuthorityFire;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMinigunReloadStartAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBMinigunInputState::AuthorityReloadStart;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMinigunReloadEndAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBMinigunInputState::AuthorityReloadEnd;
};
