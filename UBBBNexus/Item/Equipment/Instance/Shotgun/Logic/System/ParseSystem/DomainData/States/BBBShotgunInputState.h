#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/AuthorityFact/Equipment/FBBBShotgunVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/RemoteMessage/Equipment/FBBBShotgunVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunHideLocalControlPacket.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/ParseSystem/DomainData/Definitions/BBBShotgunInputSlot.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/AuthorityFact/Equipment/FBBBShotgunEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Equipment/FBBBShotgunSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Fire/FBBBShotgunBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Fire/FBBBShotgunAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Reload/FBBBShotgunLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Reload/FBBBShotgunInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/LocalControl/Reload/FBBBShotgunReloadCycleEndLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/RemoteMessage/Fire/FBBBShotgunFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/RemoteMessage/Reload/FBBBShotgunReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/RemoteMessage/Reload/FBBBShotgunReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/AuthorityFact/Fire/FBBBShotgunFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/AuthorityFact/Reload/FBBBShotgunReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Input/AuthorityFact/Reload/FBBBShotgunReloadEndAuthorityFactPacket.h"

/** 按包类型分别保存输入 本机请求和远端结果各有自己的位置 */
struct FBBBShotgunInputState final
{
    /** 接触区间的结束通知 */
    TBBBShotgunInputSlot<FBBBShotgunEndContactLocalControlPacket> EndContactLocalControl;

    /** 动作结束通知 */
    TBBBShotgunInputSlot<FBBBShotgunEndActionLocalControlPacket> EndActionLocalControl;

    /** 接触区间的开始通知 */
    TBBBShotgunInputSlot<FBBBShotgunBeginContactLocalControlPacket> BeginContactLocalControl;

    /** 动作开始通知 */
    TBBBShotgunInputSlot<FBBBShotgunBeginActionLocalControlPacket> BeginActionLocalControl;

    /** 房主分发的模型显隐结果 */
    TBBBShotgunInputSlot<FBBBShotgunVisibilityAuthorityFactPacket> VisibilityAuthorityFact;
    /** 控制端上报的模型显隐结果 */
    TBBBShotgunInputSlot<FBBBShotgunVisibilityRemoteMessagePacket> VisibilityRemoteMessage;
    /** 显示装备模型的请求 */
    TBBBShotgunInputSlot<FBBBShotgunShowLocalControlPacket> ShowLocalControl;
    /** 隐藏装备模型的请求 */
    TBBBShotgunInputSlot<FBBBShotgunHideLocalControlPacket> HideLocalControl;
    /** 装备挂接完成的通知 */
    TBBBShotgunInputSlot<FBBBShotgunEquipLocalControlPacket> Equip;

    /** 房主发来的装备挂接完成的通知 */
    TBBBShotgunInputSlot<FBBBShotgunEquipAuthorityFactPacket> AuthorityEquip;

    /** 开火动作输入 */
    TBBBShotgunInputSlot<FBBBShotgunPrimaryLocalControlPacket> Fire;

    /** 换弹动作请求 */
    TBBBShotgunInputSlot<FBBBShotgunSecondaryLocalControlPacket> Reload;

    /** 动画暂时限制输入的通知 */
    TBBBShotgunInputSlot<FBBBShotgunBlockFireLocalControlPacket> BlockFire;

    /** 动画解除输入限制的通知 */
    TBBBShotgunInputSlot<FBBBShotgunAllowFireLocalControlPacket> AllowFire;

    /** 装入通知 */
    TBBBShotgunInputSlot<FBBBShotgunLoadAmmoLocalControlPacket> LoadAmmo;

    /** 换弹动作结束通知 */
    TBBBShotgunInputSlot<FBBBShotgunInterruptReloadLocalControlPacket> InterruptReload;

    /** 一发装填动作自然结束的固定覆盖槽 */
    TBBBShotgunInputSlot<FBBBShotgunReloadCycleEndLocalControlPacket> ReloadCycleEnd;

    /** 控制端发来的开火动作序号和版本 */
    TBBBShotgunInputSlot<FBBBShotgunFireRemoteMessagePacket> RemoteFire;

    /** 控制端发来的换弹开始结果 */
    TBBBShotgunInputSlot<FBBBShotgunReloadStartRemoteMessagePacket> RemoteReloadStart;

    /** 控制端发来的换弹结束结果和完成标记 */
    TBBBShotgunInputSlot<FBBBShotgunReloadEndRemoteMessagePacket> RemoteReloadEnd;

    /** 房主发来的开火动作序号和版本 */
    TBBBShotgunInputSlot<FBBBShotgunFireAuthorityFactPacket> AuthorityFire;

    /** 房主发来的换弹开始结果 */
    TBBBShotgunInputSlot<FBBBShotgunReloadStartAuthorityFactPacket> AuthorityReloadStart;

    /** 房主发来的换弹结束结果和完成标记 */
    TBBBShotgunInputSlot<FBBBShotgunReloadEndAuthorityFactPacket> AuthorityReloadEnd;

private:
    friend struct FBBBShotgunParseDomainState;
    FBBBShotgunInputState() = default;
};
