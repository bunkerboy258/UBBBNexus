#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Reload/FBBBMeleeLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Reload/FBBBMeleeInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Fire/FBBBMeleeBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Fire/FBBBMeleeAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/AuthorityFact/Equipment/FBBBMeleeVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/RemoteMessage/Equipment/FBBBMeleeVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeHideLocalControlPacket.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ParseSystem/DomainData/Definitions/BBBMeleeInputSlot.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/AuthorityFact/Equipment/FBBBMeleeEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleePrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/LocalControl/Equipment/FBBBMeleeEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/RemoteMessage/Action/FBBBMeleeAttackStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/RemoteMessage/Action/FBBBMeleeAttackEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/AuthorityFact/Action/FBBBMeleeAttackStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Input/AuthorityFact/Action/FBBBMeleeAttackEndAuthorityFactPacket.h"

/** 按包类型分别保存输入 本机请求和远端结果各有自己的位置 */
struct FBBBMeleeInputState final
{
    /** 装入通知 */
    TBBBMeleeInputSlot<FBBBMeleeLoadAmmoLocalControlPacket> LoadAmmoLocalControl;

    /** 换弹动作结束通知 */
    TBBBMeleeInputSlot<FBBBMeleeInterruptReloadLocalControlPacket> InterruptReloadLocalControl;

    /** 动画暂时限制输入的通知 */
    TBBBMeleeInputSlot<FBBBMeleeBlockFireLocalControlPacket> BlockFireLocalControl;

    /** 动画解除输入限制的通知 */
    TBBBMeleeInputSlot<FBBBMeleeAllowFireLocalControlPacket> AllowFireLocalControl;

    /** 副动作请求 */
    TBBBMeleeInputSlot<FBBBMeleeSecondaryLocalControlPacket> SecondaryLocalControl;

    /** 房主分发的模型显隐结果 */
    TBBBMeleeInputSlot<FBBBMeleeVisibilityAuthorityFactPacket> VisibilityAuthorityFact;
    /** 控制端上报的模型显隐结果 */
    TBBBMeleeInputSlot<FBBBMeleeVisibilityRemoteMessagePacket> VisibilityRemoteMessage;
    /** 显示装备模型的请求 */
    TBBBMeleeInputSlot<FBBBMeleeShowLocalControlPacket> ShowLocalControl;
    /** 隐藏装备模型的请求 */
    TBBBMeleeInputSlot<FBBBMeleeHideLocalControlPacket> HideLocalControl;
    /** 装备挂接完成的通知 */
    TBBBMeleeInputSlot<FBBBMeleeEquipLocalControlPacket> Equip;

    /** 房主发来的装备挂接完成的通知 */
    TBBBMeleeInputSlot<FBBBMeleeEquipAuthorityFactPacket> AuthorityEquip;

    /** 主动作请求 */
    TBBBMeleeInputSlot<FBBBMeleePrimaryLocalControlPacket> Attack;

    /** 动作开始通知 */
    TBBBMeleeInputSlot<FBBBMeleeBeginActionLocalControlPacket> BeginAction;

    /** 接触区间的开始通知 */
    TBBBMeleeInputSlot<FBBBMeleeBeginContactLocalControlPacket> BeginContact;

    /** 接触区间的结束通知 */
    TBBBMeleeInputSlot<FBBBMeleeEndContactLocalControlPacket> EndContact;

    /** 动作结束通知 */
    TBBBMeleeInputSlot<FBBBMeleeEndActionLocalControlPacket> EndAction;

    /** 控制端发来的动作开始结果 */
    TBBBMeleeInputSlot<FBBBMeleeAttackStartRemoteMessagePacket> RemoteAttackStart;

    /** 控制端发来的动作结束结果 */
    TBBBMeleeInputSlot<FBBBMeleeAttackEndRemoteMessagePacket> RemoteAttackEnd;

    /** 房主发来的动作开始结果 */
    TBBBMeleeInputSlot<FBBBMeleeAttackStartAuthorityFactPacket> AuthorityAttackStart;

    /** 房主发来的动作结束结果 */
    TBBBMeleeInputSlot<FBBBMeleeAttackEndAuthorityFactPacket> AuthorityAttackEnd;

private:
    friend struct FBBBMeleeParseDomainState;
    FBBBMeleeInputState() = default;
};
