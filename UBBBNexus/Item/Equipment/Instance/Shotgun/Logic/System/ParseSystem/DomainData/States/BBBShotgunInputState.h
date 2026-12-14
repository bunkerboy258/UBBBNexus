#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/BBBEquipmentInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Reload/FBBBShotgunReloadCycleEndLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/RemoteMessage/Fire/FBBBShotgunFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/RemoteMessage/Reload/FBBBShotgunReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/RemoteMessage/Reload/FBBBShotgunReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/AuthorityFact/Fire/FBBBShotgunFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/AuthorityFact/Reload/FBBBShotgunReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/AuthorityFact/Reload/FBBBShotgunReloadEndAuthorityFactPacket.h"

/** 公共槽位由基类声明. 这里只列本实例独有的输入. */
struct FBBBShotgunInputState final : public FBBBEquipmentInputState
{
    TBBBEquipmentInputSlot<FBBBShotgunReloadCycleEndLocalControlPacket> ReloadCycleEnd;
    TBBBEquipmentInputSlot<FBBBShotgunFireRemoteMessagePacket> RemoteFire;
    TBBBEquipmentInputSlot<FBBBShotgunReloadStartRemoteMessagePacket> RemoteReloadStart;
    TBBBEquipmentInputSlot<FBBBShotgunReloadEndRemoteMessagePacket> RemoteReloadEnd;
    TBBBEquipmentInputSlot<FBBBShotgunFireAuthorityFactPacket> AuthorityFire;
    TBBBEquipmentInputSlot<FBBBShotgunReloadStartAuthorityFactPacket> AuthorityReloadStart;
    TBBBEquipmentInputSlot<FBBBShotgunReloadEndAuthorityFactPacket> AuthorityReloadEnd;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBShotgunReloadCycleEndLocalControlPacket>
{
    static constexpr auto Member = &FBBBShotgunInputState::ReloadCycleEnd;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBShotgunFireRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBShotgunInputState::RemoteFire;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBShotgunReloadStartRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBShotgunInputState::RemoteReloadStart;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBShotgunReloadEndRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBShotgunInputState::RemoteReloadEnd;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBShotgunFireAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBShotgunInputState::AuthorityFire;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBShotgunReloadStartAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBShotgunInputState::AuthorityReloadStart;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBShotgunReloadEndAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBShotgunInputState::AuthorityReloadEnd;
};
