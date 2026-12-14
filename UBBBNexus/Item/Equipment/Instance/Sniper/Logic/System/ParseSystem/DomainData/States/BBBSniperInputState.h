#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Equipment/FBBBSniperEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Equipment/FBBBSniperEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Equipment/FBBBSniperBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Equipment/FBBBSniperBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/AuthorityFact/Equipment/FBBBSniperVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/RemoteMessage/Equipment/FBBBSniperVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Equipment/FBBBSniperShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Equipment/FBBBSniperHideLocalControlPacket.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ParseSystem/DomainData/Definitions/BBBSniperInputSlot.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Equipment/FBBBSniperEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/AuthorityFact/Equipment/FBBBSniperEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Equipment/FBBBSniperPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Equipment/FBBBSniperSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Fire/FBBBSniperBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Fire/FBBBSniperAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Reload/FBBBSniperLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/LocalControl/Reload/FBBBSniperInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/RemoteMessage/Fire/FBBBSniperFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/RemoteMessage/Reload/FBBBSniperReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/RemoteMessage/Reload/FBBBSniperReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/AuthorityFact/Fire/FBBBSniperFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/AuthorityFact/Reload/FBBBSniperReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Input/AuthorityFact/Reload/FBBBSniperReloadEndAuthorityFactPacket.h"

/** 按包类型分别保存输入 本机请求和远端结果各有自己的位置 */
struct FBBBSniperInputState final
{
    /** 接触区间的结束通知 */
    TBBBSniperInputSlot<FBBBSniperEndContactLocalControlPacket> EndContactLocalControl;

    /** 动作结束通知 */
    TBBBSniperInputSlot<FBBBSniperEndActionLocalControlPacket> EndActionLocalControl;

    /** 接触区间的开始通知 */
    TBBBSniperInputSlot<FBBBSniperBeginContactLocalControlPacket> BeginContactLocalControl;

    /** 动作开始通知 */
    TBBBSniperInputSlot<FBBBSniperBeginActionLocalControlPacket> BeginActionLocalControl;

    /** 房主分发的模型显隐结果 */
    TBBBSniperInputSlot<FBBBSniperVisibilityAuthorityFactPacket> VisibilityAuthorityFact;
    /** 控制端上报的模型显隐结果 */
    TBBBSniperInputSlot<FBBBSniperVisibilityRemoteMessagePacket> VisibilityRemoteMessage;
    /** 显示装备模型的请求 */
    TBBBSniperInputSlot<FBBBSniperShowLocalControlPacket> ShowLocalControl;
    /** 隐藏装备模型的请求 */
    TBBBSniperInputSlot<FBBBSniperHideLocalControlPacket> HideLocalControl;
    /** 装备挂接完成的通知 */
    TBBBSniperInputSlot<FBBBSniperEquipLocalControlPacket> Equip;

    /** 房主发来的装备挂接完成的通知 */
    TBBBSniperInputSlot<FBBBSniperEquipAuthorityFactPacket> AuthorityEquip;

    /** 开火动作输入 */
    TBBBSniperInputSlot<FBBBSniperPrimaryLocalControlPacket> Fire;

    /** 换弹动作请求 */
    TBBBSniperInputSlot<FBBBSniperSecondaryLocalControlPacket> Reload;

    /** 动画暂时限制输入的通知 */
    TBBBSniperInputSlot<FBBBSniperBlockFireLocalControlPacket> BlockFire;

    /** 动画解除输入限制的通知 */
    TBBBSniperInputSlot<FBBBSniperAllowFireLocalControlPacket> AllowFire;

    /** 动画到达装入帧的通知 */
    TBBBSniperInputSlot<FBBBSniperLoadAmmoLocalControlPacket> LoadMagazine;

    /** 换弹动作结束通知 */
    TBBBSniperInputSlot<FBBBSniperInterruptReloadLocalControlPacket> InterruptReload;

    /** 控制端发来的开火动作序号和版本 */
    TBBBSniperInputSlot<FBBBSniperFireRemoteMessagePacket> RemoteFire;

    /** 控制端发来的换弹开始结果 */
    TBBBSniperInputSlot<FBBBSniperReloadStartRemoteMessagePacket> RemoteReloadStart;

    /** 控制端发来的换弹结束结果和完成标记 */
    TBBBSniperInputSlot<FBBBSniperReloadEndRemoteMessagePacket> RemoteReloadEnd;

    /** 房主发来的开火动作序号和版本 */
    TBBBSniperInputSlot<FBBBSniperFireAuthorityFactPacket> AuthorityFire;

    /** 房主发来的换弹开始结果 */
    TBBBSniperInputSlot<FBBBSniperReloadStartAuthorityFactPacket> AuthorityReloadStart;

    /** 房主发来的换弹结束结果和完成标记 */
    TBBBSniperInputSlot<FBBBSniperReloadEndAuthorityFactPacket> AuthorityReloadEnd;

private:
    friend struct FBBBSniperParseDomainState;
    FBBBSniperInputState() = default;
};
