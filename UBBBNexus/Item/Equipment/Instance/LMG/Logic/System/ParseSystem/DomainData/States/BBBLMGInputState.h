#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Equipment/FBBBLMGEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Equipment/FBBBLMGEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Equipment/FBBBLMGBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Equipment/FBBBLMGBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/AuthorityFact/Equipment/FBBBLMGVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/RemoteMessage/Equipment/FBBBLMGVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Equipment/FBBBLMGShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Equipment/FBBBLMGHideLocalControlPacket.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/ParseSystem/DomainData/Definitions/BBBLMGInputSlot.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Equipment/FBBBLMGEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/AuthorityFact/Equipment/FBBBLMGEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Equipment/FBBBLMGPrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Equipment/FBBBLMGSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Fire/FBBBLMGBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Fire/FBBBLMGAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Reload/FBBBLMGLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/LocalControl/Reload/FBBBLMGInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/RemoteMessage/Fire/FBBBLMGFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/RemoteMessage/Reload/FBBBLMGReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/RemoteMessage/Reload/FBBBLMGReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/AuthorityFact/Fire/FBBBLMGFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/AuthorityFact/Reload/FBBBLMGReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Input/AuthorityFact/Reload/FBBBLMGReloadEndAuthorityFactPacket.h"

/** 按包类型分别保存输入 本机请求和远端结果各有自己的位置 */
struct FBBBLMGInputState final
{
    /** 接触区间的结束通知 */
    TBBBLMGInputSlot<FBBBLMGEndContactLocalControlPacket> EndContactLocalControl;

    /** 动作结束通知 */
    TBBBLMGInputSlot<FBBBLMGEndActionLocalControlPacket> EndActionLocalControl;

    /** 接触区间的开始通知 */
    TBBBLMGInputSlot<FBBBLMGBeginContactLocalControlPacket> BeginContactLocalControl;

    /** 动作开始通知 */
    TBBBLMGInputSlot<FBBBLMGBeginActionLocalControlPacket> BeginActionLocalControl;

    /** 房主分发的模型显隐结果 */
    TBBBLMGInputSlot<FBBBLMGVisibilityAuthorityFactPacket> VisibilityAuthorityFact;
    /** 控制端上报的模型显隐结果 */
    TBBBLMGInputSlot<FBBBLMGVisibilityRemoteMessagePacket> VisibilityRemoteMessage;
    /** 显示装备模型的请求 */
    TBBBLMGInputSlot<FBBBLMGShowLocalControlPacket> ShowLocalControl;
    /** 隐藏装备模型的请求 */
    TBBBLMGInputSlot<FBBBLMGHideLocalControlPacket> HideLocalControl;
    /** 装备挂接完成的通知 */
    TBBBLMGInputSlot<FBBBLMGEquipLocalControlPacket> Equip;

    /** 房主发来的装备挂接完成的通知 */
    TBBBLMGInputSlot<FBBBLMGEquipAuthorityFactPacket> AuthorityEquip;

    /** 开火动作输入 */
    TBBBLMGInputSlot<FBBBLMGPrimaryLocalControlPacket> Fire;

    /** 换弹动作请求 */
    TBBBLMGInputSlot<FBBBLMGSecondaryLocalControlPacket> Reload;

    /** 动画暂时限制输入的通知 */
    TBBBLMGInputSlot<FBBBLMGBlockFireLocalControlPacket> BlockFire;

    /** 动画解除输入限制的通知 */
    TBBBLMGInputSlot<FBBBLMGAllowFireLocalControlPacket> AllowFire;

    /** 动画到达装入帧的通知 */
    TBBBLMGInputSlot<FBBBLMGLoadAmmoLocalControlPacket> LoadMagazine;

    /** 换弹动作结束通知 */
    TBBBLMGInputSlot<FBBBLMGInterruptReloadLocalControlPacket> InterruptReload;

    /** 控制端发来的开火动作序号和版本 */
    TBBBLMGInputSlot<FBBBLMGFireRemoteMessagePacket> RemoteFire;

    /** 控制端发来的换弹开始结果 */
    TBBBLMGInputSlot<FBBBLMGReloadStartRemoteMessagePacket> RemoteReloadStart;

    /** 控制端发来的换弹结束结果和完成标记 */
    TBBBLMGInputSlot<FBBBLMGReloadEndRemoteMessagePacket> RemoteReloadEnd;

    /** 房主发来的开火动作序号和版本 */
    TBBBLMGInputSlot<FBBBLMGFireAuthorityFactPacket> AuthorityFire;

    /** 房主发来的换弹开始结果 */
    TBBBLMGInputSlot<FBBBLMGReloadStartAuthorityFactPacket> AuthorityReloadStart;

    /** 房主发来的换弹结束结果和完成标记 */
    TBBBLMGInputSlot<FBBBLMGReloadEndAuthorityFactPacket> AuthorityReloadEnd;

private:
    friend struct FBBBLMGParseDomainState;
    FBBBLMGInputState() = default;
};
