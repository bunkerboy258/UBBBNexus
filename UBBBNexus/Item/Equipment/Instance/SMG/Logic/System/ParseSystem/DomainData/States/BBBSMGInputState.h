#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Equipment/FBBBSMGEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Equipment/FBBBSMGEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Equipment/FBBBSMGBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Equipment/FBBBSMGBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/AuthorityFact/Equipment/FBBBSMGVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/RemoteMessage/Equipment/FBBBSMGVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Equipment/FBBBSMGShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Equipment/FBBBSMGHideLocalControlPacket.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/ParseSystem/DomainData/Definitions/BBBSMGInputSlot.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Equipment/FBBBSMGEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/AuthorityFact/Equipment/FBBBSMGEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Equipment/FBBBSMGPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Equipment/FBBBSMGSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Fire/FBBBSMGBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Fire/FBBBSMGAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Reload/FBBBSMGLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/LocalControl/Reload/FBBBSMGInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/RemoteMessage/Fire/FBBBSMGFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/RemoteMessage/Reload/FBBBSMGReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/RemoteMessage/Reload/FBBBSMGReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/AuthorityFact/Fire/FBBBSMGFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/AuthorityFact/Reload/FBBBSMGReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Input/AuthorityFact/Reload/FBBBSMGReloadEndAuthorityFactPacket.h"

/** 按包类型分别保存输入 本机请求和远端结果各有自己的位置 */
struct FBBBSMGInputState final
{
    /** 接触区间的结束通知 */
    TBBBSMGInputSlot<FBBBSMGEndContactLocalControlPacket> EndContactLocalControl;

    /** 动作结束通知 */
    TBBBSMGInputSlot<FBBBSMGEndActionLocalControlPacket> EndActionLocalControl;

    /** 接触区间的开始通知 */
    TBBBSMGInputSlot<FBBBSMGBeginContactLocalControlPacket> BeginContactLocalControl;

    /** 动作开始通知 */
    TBBBSMGInputSlot<FBBBSMGBeginActionLocalControlPacket> BeginActionLocalControl;

    /** 房主分发的模型显隐结果 */
    TBBBSMGInputSlot<FBBBSMGVisibilityAuthorityFactPacket> VisibilityAuthorityFact;
    /** 控制端上报的模型显隐结果 */
    TBBBSMGInputSlot<FBBBSMGVisibilityRemoteMessagePacket> VisibilityRemoteMessage;
    /** 显示装备模型的请求 */
    TBBBSMGInputSlot<FBBBSMGShowLocalControlPacket> ShowLocalControl;
    /** 隐藏装备模型的请求 */
    TBBBSMGInputSlot<FBBBSMGHideLocalControlPacket> HideLocalControl;
    /** 装备挂接完成的通知 */
    TBBBSMGInputSlot<FBBBSMGEquipLocalControlPacket> Equip;

    /** 房主发来的装备挂接完成的通知 */
    TBBBSMGInputSlot<FBBBSMGEquipAuthorityFactPacket> AuthorityEquip;

    /** 开火动作输入 */
    TBBBSMGInputSlot<FBBBSMGPrimaryLocalControlPacket> Fire;

    /** 换弹动作请求 */
    TBBBSMGInputSlot<FBBBSMGSecondaryLocalControlPacket> Reload;

    /** 动画暂时限制输入的通知 */
    TBBBSMGInputSlot<FBBBSMGBlockFireLocalControlPacket> BlockFire;

    /** 动画解除输入限制的通知 */
    TBBBSMGInputSlot<FBBBSMGAllowFireLocalControlPacket> AllowFire;

    /** 动画到达装入帧的通知 */
    TBBBSMGInputSlot<FBBBSMGLoadAmmoLocalControlPacket> LoadMagazine;

    /** 换弹动作结束通知 */
    TBBBSMGInputSlot<FBBBSMGInterruptReloadLocalControlPacket> InterruptReload;

    /** 控制端发来的开火动作序号和版本 */
    TBBBSMGInputSlot<FBBBSMGFireRemoteMessagePacket> RemoteFire;

    /** 控制端发来的换弹开始结果 */
    TBBBSMGInputSlot<FBBBSMGReloadStartRemoteMessagePacket> RemoteReloadStart;

    /** 控制端发来的换弹结束结果和完成标记 */
    TBBBSMGInputSlot<FBBBSMGReloadEndRemoteMessagePacket> RemoteReloadEnd;

    /** 房主发来的开火动作序号和版本 */
    TBBBSMGInputSlot<FBBBSMGFireAuthorityFactPacket> AuthorityFire;

    /** 房主发来的换弹开始结果 */
    TBBBSMGInputSlot<FBBBSMGReloadStartAuthorityFactPacket> AuthorityReloadStart;

    /** 房主发来的换弹结束结果和完成标记 */
    TBBBSMGInputSlot<FBBBSMGReloadEndAuthorityFactPacket> AuthorityReloadEnd;

private:
    friend struct FBBBSMGParseDomainState;
    FBBBSMGInputState() = default;
};
