#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Equipment/FBBBMinigunVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/RemoteMessage/Equipment/FBBBMinigunVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunHideLocalControlPacket.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/RemoteMessage/Fire/FBBBMinigunSpinRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Fire/FBBBMinigunSpinAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/ParseSystem/DomainData/Definitions/BBBMinigunInputSlot.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Equipment/FBBBMinigunEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Equipment/FBBBMinigunSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Fire/FBBBMinigunBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Fire/FBBBMinigunAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Reload/FBBBMinigunLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/LocalControl/Reload/FBBBMinigunInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/RemoteMessage/Fire/FBBBMinigunFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/RemoteMessage/Reload/FBBBMinigunReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/RemoteMessage/Reload/FBBBMinigunReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Fire/FBBBMinigunFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Reload/FBBBMinigunReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Input/AuthorityFact/Reload/FBBBMinigunReloadEndAuthorityFactPacket.h"

/** 按包类型分别保存输入 本机请求和远端结果各有自己的位置 */
struct FBBBMinigunInputState final
{
    /** 接触区间的结束通知 */
    TBBBMinigunInputSlot<FBBBMinigunEndContactLocalControlPacket> EndContactLocalControl;

    /** 动作结束通知 */
    TBBBMinigunInputSlot<FBBBMinigunEndActionLocalControlPacket> EndActionLocalControl;

    /** 接触区间的开始通知 */
    TBBBMinigunInputSlot<FBBBMinigunBeginContactLocalControlPacket> BeginContactLocalControl;

    /** 动作开始通知 */
    TBBBMinigunInputSlot<FBBBMinigunBeginActionLocalControlPacket> BeginActionLocalControl;

    /** 房主分发的模型显隐结果 */
    TBBBMinigunInputSlot<FBBBMinigunVisibilityAuthorityFactPacket> VisibilityAuthorityFact;
    /** 控制端上报的模型显隐结果 */
    TBBBMinigunInputSlot<FBBBMinigunVisibilityRemoteMessagePacket> VisibilityRemoteMessage;
    /** 显示装备模型的请求 */
    TBBBMinigunInputSlot<FBBBMinigunShowLocalControlPacket> ShowLocalControl;
    /** 隐藏装备模型的请求 */
    TBBBMinigunInputSlot<FBBBMinigunHideLocalControlPacket> HideLocalControl;
    /** 收到的电机事件消息固定槽位 */
    TBBBMinigunInputSlot<FBBBMinigunSpinRemoteMessagePacket> RemoteSpin;

    /** 收到的电机权威结果固定槽位 */
    TBBBMinigunInputSlot<FBBBMinigunSpinAuthorityFactPacket> AuthoritySpin;

    /** 装备挂接完成的通知 */
    TBBBMinigunInputSlot<FBBBMinigunEquipLocalControlPacket> Equip;

    /** 房主发来的装备挂接完成的通知 */
    TBBBMinigunInputSlot<FBBBMinigunEquipAuthorityFactPacket> AuthorityEquip;

    /** 开火动作输入 */
    TBBBMinigunInputSlot<FBBBMinigunPrimaryLocalControlPacket> Fire;

    /** 换弹动作请求 */
    TBBBMinigunInputSlot<FBBBMinigunSecondaryLocalControlPacket> Reload;

    /** 动画暂时限制输入的通知 */
    TBBBMinigunInputSlot<FBBBMinigunBlockFireLocalControlPacket> BlockFire;

    /** 动画解除输入限制的通知 */
    TBBBMinigunInputSlot<FBBBMinigunAllowFireLocalControlPacket> AllowFire;

    /** 动画到达装入帧的通知 */
    TBBBMinigunInputSlot<FBBBMinigunLoadAmmoLocalControlPacket> LoadMagazine;

    /** 换弹动作结束通知 */
    TBBBMinigunInputSlot<FBBBMinigunInterruptReloadLocalControlPacket> InterruptReload;

    /** 控制端发来的开火动作序号和版本 */
    TBBBMinigunInputSlot<FBBBMinigunFireRemoteMessagePacket> RemoteFire;

    /** 控制端发来的换弹开始结果 */
    TBBBMinigunInputSlot<FBBBMinigunReloadStartRemoteMessagePacket> RemoteReloadStart;

    /** 控制端发来的换弹结束结果和完成标记 */
    TBBBMinigunInputSlot<FBBBMinigunReloadEndRemoteMessagePacket> RemoteReloadEnd;

    /** 房主发来的开火动作序号和版本 */
    TBBBMinigunInputSlot<FBBBMinigunFireAuthorityFactPacket> AuthorityFire;

    /** 房主发来的换弹开始结果 */
    TBBBMinigunInputSlot<FBBBMinigunReloadStartAuthorityFactPacket> AuthorityReloadStart;

    /** 房主发来的换弹结束结果和完成标记 */
    TBBBMinigunInputSlot<FBBBMinigunReloadEndAuthorityFactPacket> AuthorityReloadEnd;

private:
    friend struct FBBBMinigunParseDomainState;
    FBBBMinigunInputState() = default;
};
