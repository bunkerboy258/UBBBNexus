#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Equipment/FBBBRevolverEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Equipment/FBBBRevolverEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Equipment/FBBBRevolverBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Equipment/FBBBRevolverBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/AuthorityFact/Equipment/FBBBRevolverVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/RemoteMessage/Equipment/FBBBRevolverVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Equipment/FBBBRevolverShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Equipment/FBBBRevolverHideLocalControlPacket.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ParseSystem/DomainData/Definitions/BBBRevolverInputSlot.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Equipment/FBBBRevolverEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/AuthorityFact/Equipment/FBBBRevolverEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Equipment/FBBBRevolverPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Equipment/FBBBRevolverSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Fire/FBBBRevolverBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Fire/FBBBRevolverAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Reload/FBBBRevolverLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/LocalControl/Reload/FBBBRevolverInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/RemoteMessage/Fire/FBBBRevolverFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/RemoteMessage/Reload/FBBBRevolverReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/RemoteMessage/Reload/FBBBRevolverReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/AuthorityFact/Fire/FBBBRevolverFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/AuthorityFact/Reload/FBBBRevolverReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Input/AuthorityFact/Reload/FBBBRevolverReloadEndAuthorityFactPacket.h"

/** 按包类型分别保存输入 本机请求和远端结果各有自己的位置 */
struct FBBBRevolverInputState final
{
    /** 接触区间的结束通知 */
    TBBBRevolverInputSlot<FBBBRevolverEndContactLocalControlPacket> EndContactLocalControl;

    /** 动作结束通知 */
    TBBBRevolverInputSlot<FBBBRevolverEndActionLocalControlPacket> EndActionLocalControl;

    /** 接触区间的开始通知 */
    TBBBRevolverInputSlot<FBBBRevolverBeginContactLocalControlPacket> BeginContactLocalControl;

    /** 动作开始通知 */
    TBBBRevolverInputSlot<FBBBRevolverBeginActionLocalControlPacket> BeginActionLocalControl;

    /** 房主分发的模型显隐结果 */
    TBBBRevolverInputSlot<FBBBRevolverVisibilityAuthorityFactPacket> VisibilityAuthorityFact;
    /** 控制端上报的模型显隐结果 */
    TBBBRevolverInputSlot<FBBBRevolverVisibilityRemoteMessagePacket> VisibilityRemoteMessage;
    /** 显示装备模型的请求 */
    TBBBRevolverInputSlot<FBBBRevolverShowLocalControlPacket> ShowLocalControl;
    /** 隐藏装备模型的请求 */
    TBBBRevolverInputSlot<FBBBRevolverHideLocalControlPacket> HideLocalControl;
    /** 装备挂接完成的通知 */
    TBBBRevolverInputSlot<FBBBRevolverEquipLocalControlPacket> Equip;

    /** 房主发来的装备挂接完成的通知 */
    TBBBRevolverInputSlot<FBBBRevolverEquipAuthorityFactPacket> AuthorityEquip;

    /** 开火动作输入 */
    TBBBRevolverInputSlot<FBBBRevolverPrimaryLocalControlPacket> Fire;

    /** 换弹动作请求 */
    TBBBRevolverInputSlot<FBBBRevolverSecondaryLocalControlPacket> Reload;

    /** 动画暂时限制输入的通知 */
    TBBBRevolverInputSlot<FBBBRevolverBlockFireLocalControlPacket> BlockFire;

    /** 动画解除输入限制的通知 */
    TBBBRevolverInputSlot<FBBBRevolverAllowFireLocalControlPacket> AllowFire;

    /** 动画到达装入帧的通知 */
    TBBBRevolverInputSlot<FBBBRevolverLoadAmmoLocalControlPacket> LoadMagazine;

    /** 换弹动作结束通知 */
    TBBBRevolverInputSlot<FBBBRevolverInterruptReloadLocalControlPacket> InterruptReload;

    /** 控制端发来的开火动作序号和版本 */
    TBBBRevolverInputSlot<FBBBRevolverFireRemoteMessagePacket> RemoteFire;

    /** 控制端发来的换弹开始结果 */
    TBBBRevolverInputSlot<FBBBRevolverReloadStartRemoteMessagePacket> RemoteReloadStart;

    /** 控制端发来的换弹结束结果和完成标记 */
    TBBBRevolverInputSlot<FBBBRevolverReloadEndRemoteMessagePacket> RemoteReloadEnd;

    /** 房主发来的开火动作序号和版本 */
    TBBBRevolverInputSlot<FBBBRevolverFireAuthorityFactPacket> AuthorityFire;

    /** 房主发来的换弹开始结果 */
    TBBBRevolverInputSlot<FBBBRevolverReloadStartAuthorityFactPacket> AuthorityReloadStart;

    /** 房主发来的换弹结束结果和完成标记 */
    TBBBRevolverInputSlot<FBBBRevolverReloadEndAuthorityFactPacket> AuthorityReloadEnd;

private:
    friend struct FBBBRevolverParseDomainState;
    FBBBRevolverInputState() = default;
};
