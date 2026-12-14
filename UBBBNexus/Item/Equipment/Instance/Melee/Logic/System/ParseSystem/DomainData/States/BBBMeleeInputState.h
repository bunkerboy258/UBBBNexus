#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/BBBEquipmentInputState.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/RemoteMessage/Action/FBBBMeleeAttackStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/RemoteMessage/Action/FBBBMeleeAttackEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/AuthorityFact/Action/FBBBMeleeAttackStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/AuthorityFact/Action/FBBBMeleeAttackEndAuthorityFactPacket.h"

/** 公共槽位由基类声明. 这里只列本实例独有的输入. */
struct FBBBMeleeInputState final : public FBBBEquipmentInputState
{
    TBBBEquipmentInputSlot<FBBBMeleeAttackStartRemoteMessagePacket> RemoteAttackStart;
    TBBBEquipmentInputSlot<FBBBMeleeAttackEndRemoteMessagePacket> RemoteAttackEnd;
    TBBBEquipmentInputSlot<FBBBMeleeAttackStartAuthorityFactPacket> AuthorityAttackStart;
    TBBBEquipmentInputSlot<FBBBMeleeAttackEndAuthorityFactPacket> AuthorityAttackEnd;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMeleeAttackStartRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBMeleeInputState::RemoteAttackStart;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMeleeAttackEndRemoteMessagePacket>
{
    static constexpr auto Member = &FBBBMeleeInputState::RemoteAttackEnd;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMeleeAttackStartAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBMeleeInputState::AuthorityAttackStart;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBMeleeAttackEndAuthorityFactPacket>
{
    static constexpr auto Member = &FBBBMeleeInputState::AuthorityAttackEnd;
};
