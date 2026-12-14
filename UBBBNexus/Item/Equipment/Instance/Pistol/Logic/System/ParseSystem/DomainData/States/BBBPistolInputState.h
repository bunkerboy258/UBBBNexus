#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Equipment/FBBBPistolEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Equipment/FBBBPistolEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Equipment/FBBBPistolBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Equipment/FBBBPistolBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/AuthorityFact/Equipment/FBBBPistolVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/RemoteMessage/Equipment/FBBBPistolVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Equipment/FBBBPistolShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Equipment/FBBBPistolHideLocalControlPacket.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/ParseSystem/DomainData/Definitions/BBBPistolInputSlot.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Equipment/FBBBPistolEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/AuthorityFact/Equipment/FBBBPistolEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Equipment/FBBBPistolPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Equipment/FBBBPistolSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Fire/FBBBPistolBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Fire/FBBBPistolAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Reload/FBBBPistolLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/LocalControl/Reload/FBBBPistolInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/RemoteMessage/Fire/FBBBPistolFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/RemoteMessage/Reload/FBBBPistolReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/RemoteMessage/Reload/FBBBPistolReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/AuthorityFact/Fire/FBBBPistolFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/AuthorityFact/Reload/FBBBPistolReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Input/AuthorityFact/Reload/FBBBPistolReloadEndAuthorityFactPacket.h"

/** 按包类型分别保存输入 本机请求和远端结果各有自己的位置 */
struct FBBBPistolInputState final
{
    /** 接触区间的结束通知 */
    TBBBPistolInputSlot<FBBBPistolEndContactLocalControlPacket> EndContactLocalControl;

    /** 动作结束通知 */
    TBBBPistolInputSlot<FBBBPistolEndActionLocalControlPacket> EndActionLocalControl;

    /** 接触区间的开始通知 */
    TBBBPistolInputSlot<FBBBPistolBeginContactLocalControlPacket> BeginContactLocalControl;

    /** 动作开始通知 */
    TBBBPistolInputSlot<FBBBPistolBeginActionLocalControlPacket> BeginActionLocalControl;

    /** 房主分发的模型显隐结果 */
    TBBBPistolInputSlot<FBBBPistolVisibilityAuthorityFactPacket> VisibilityAuthorityFact;
    /** 控制端上报的模型显隐结果 */
    TBBBPistolInputSlot<FBBBPistolVisibilityRemoteMessagePacket> VisibilityRemoteMessage;
    /** 显示装备模型的请求 */
    TBBBPistolInputSlot<FBBBPistolShowLocalControlPacket> ShowLocalControl;
    /** 隐藏装备模型的请求 */
    TBBBPistolInputSlot<FBBBPistolHideLocalControlPacket> HideLocalControl;
    /** 装备挂接完成的通知 */
    TBBBPistolInputSlot<FBBBPistolEquipLocalControlPacket> Equip;

    /** 房主发来的装备挂接完成的通知 */
    TBBBPistolInputSlot<FBBBPistolEquipAuthorityFactPacket> AuthorityEquip;

    /** 开火动作输入 */
    TBBBPistolInputSlot<FBBBPistolPrimaryLocalControlPacket> Fire;

    /** 换弹动作请求 */
    TBBBPistolInputSlot<FBBBPistolSecondaryLocalControlPacket> Reload;

    /** 动画暂时限制输入的通知 */
    TBBBPistolInputSlot<FBBBPistolBlockFireLocalControlPacket> BlockFire;

    /** 动画解除输入限制的通知 */
    TBBBPistolInputSlot<FBBBPistolAllowFireLocalControlPacket> AllowFire;

    /** 动画到达装入帧的通知 */
    TBBBPistolInputSlot<FBBBPistolLoadAmmoLocalControlPacket> LoadMagazine;

    /** 换弹动作结束通知 */
    TBBBPistolInputSlot<FBBBPistolInterruptReloadLocalControlPacket> InterruptReload;

    /** 控制端发来的开火动作序号和版本 */
    TBBBPistolInputSlot<FBBBPistolFireRemoteMessagePacket> RemoteFire;

    /** 控制端发来的换弹开始结果 */
    TBBBPistolInputSlot<FBBBPistolReloadStartRemoteMessagePacket> RemoteReloadStart;

    /** 控制端发来的换弹结束结果和完成标记 */
    TBBBPistolInputSlot<FBBBPistolReloadEndRemoteMessagePacket> RemoteReloadEnd;

    /** 房主发来的开火动作序号和版本 */
    TBBBPistolInputSlot<FBBBPistolFireAuthorityFactPacket> AuthorityFire;

    /** 房主发来的换弹开始结果 */
    TBBBPistolInputSlot<FBBBPistolReloadStartAuthorityFactPacket> AuthorityReloadStart;

    /** 房主发来的换弹结束结果和完成标记 */
    TBBBPistolInputSlot<FBBBPistolReloadEndAuthorityFactPacket> AuthorityReloadEnd;

private:
    friend struct FBBBPistolParseDomainState;
    FBBBPistolInputState() = default;
};
