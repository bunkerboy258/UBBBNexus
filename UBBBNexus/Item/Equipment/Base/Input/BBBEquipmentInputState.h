#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/AuthorityFact/Equipment/FBBBEquipmentEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/AuthorityFact/Equipment/FBBBEquipmentVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentHideLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Fire/FBBBEquipmentBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Reload/FBBBEquipmentInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Reload/FBBBEquipmentLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/RemoteMessage/Equipment/FBBBEquipmentVisibilityRemoteMessagePacket.h"

/** 一个包类型对应一个槽位. 同轮重复提交由包自己合并. */
template<typename TPacket>
struct TBBBEquipmentInputSlot final
{
    bool bActive = false;
    TPacket Data{};
};

/** 实例输入状态继承这一组槽位. 默认主操作请求代表一次按下 但空槽从零开始累计. */
struct FBBBEquipmentInputState
{
    TBBBEquipmentInputSlot<FBBBEquipmentEquipAuthorityFactPacket<>> EquipAuthorityFact;
    TBBBEquipmentInputSlot<FBBBEquipmentVisibilityAuthorityFactPacket<>> VisibilityAuthorityFact;
    TBBBEquipmentInputSlot<FBBBEquipmentBeginActionLocalControlPacket<>> BeginActionLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentBeginContactLocalControlPacket<>> BeginContactLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentEndActionLocalControlPacket<>> EndActionLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentEndContactLocalControlPacket<>> EndContactLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentEquipLocalControlPacket<>> EquipLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentHideLocalControlPacket<>> HideLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentPrimaryLocalControlPacket<>> PrimaryLocalControl{false, {0}};
    TBBBEquipmentInputSlot<FBBBEquipmentSecondaryLocalControlPacket<>> SecondaryLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentShowLocalControlPacket<>> ShowLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentAllowFireLocalControlPacket<>> AllowFireLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentBlockFireLocalControlPacket<>> BlockFireLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentInterruptReloadLocalControlPacket<>> InterruptReloadLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentLoadAmmoLocalControlPacket<>> LoadAmmoLocalControl;
    TBBBEquipmentInputSlot<FBBBEquipmentVisibilityRemoteMessagePacket<>> VisibilityRemoteMessage;
};

template<typename TPacket>
struct TBBBEquipmentInputSlotSelector;

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentEquipAuthorityFactPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::EquipAuthorityFact;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentVisibilityAuthorityFactPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::VisibilityAuthorityFact;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentBeginActionLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::BeginActionLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentBeginContactLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::BeginContactLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentEndActionLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::EndActionLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentEndContactLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::EndContactLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentEquipLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::EquipLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentHideLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::HideLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentPrimaryLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::PrimaryLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentSecondaryLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::SecondaryLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentShowLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::ShowLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentAllowFireLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::AllowFireLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentBlockFireLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::BlockFireLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentInterruptReloadLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::InterruptReloadLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentLoadAmmoLocalControlPacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::LoadAmmoLocalControl;
};

template<>
struct TBBBEquipmentInputSlotSelector<FBBBEquipmentVisibilityRemoteMessagePacket<>>
{
    static constexpr auto Member = &FBBBEquipmentInputState::VisibilityRemoteMessage;
};

/** 成员指针既能选中继承来的公共槽位 也能选中实例独有的槽位. */
template<typename TState, typename TPacket>
void AccumulateEquipmentInput(TState &State, const TPacket &Packet)
{
    auto &Slot = State.*TBBBEquipmentInputSlotSelector<TPacket>::Member;
    Slot.Data.Accumulate(Packet);
    Slot.bActive = true;
}
