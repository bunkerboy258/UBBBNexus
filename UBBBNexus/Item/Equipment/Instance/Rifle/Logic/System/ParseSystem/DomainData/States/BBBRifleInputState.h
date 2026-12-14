#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Equipment/FBBBRifleVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Equipment/FBBBRifleVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleHideLocalControlPacket.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/DomainData/Definitions/BBBRifleInputSlot.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Equipment/FBBBRifleEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRiflePrimaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleSecondaryLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Fire/FBBBRifleBlockFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Fire/FBBBRifleAllowFireLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Reload/FBBBRifleLoadAmmoLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Reload/FBBBRifleInterruptReloadLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Fire/FBBBRifleFireRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Reload/FBBBRifleReloadStartRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Reload/FBBBRifleReloadEndRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Fire/FBBBRifleFireAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Reload/FBBBRifleReloadStartAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Reload/FBBBRifleReloadEndAuthorityFactPacket.h"

/** 每种包独占一个槽位. 解析顺序由 ParseProcessor::Update 指定 与字段排列顺序无关. */
struct FBBBRifleInputState final
{
    /** 接触区间的结束通知 */
    TBBBRifleInputSlot<FBBBRifleEndContactLocalControlPacket> EndContactLocalControl;

    /** 动作结束通知 */
    TBBBRifleInputSlot<FBBBRifleEndActionLocalControlPacket> EndActionLocalControl;

    /** 接触区间的开始通知 */
    TBBBRifleInputSlot<FBBBRifleBeginContactLocalControlPacket> BeginContactLocalControl;

    /** 动作开始通知 */
    TBBBRifleInputSlot<FBBBRifleBeginActionLocalControlPacket> BeginActionLocalControl;

    /** 房主分发的模型显隐结果 */
    TBBBRifleInputSlot<FBBBRifleVisibilityAuthorityFactPacket> VisibilityAuthorityFact;

    /** 控制端上报的模型显隐结果 */
    TBBBRifleInputSlot<FBBBRifleVisibilityRemoteMessagePacket> VisibilityRemoteMessage;

    /** 显示装备模型的请求 */
    TBBBRifleInputSlot<FBBBRifleShowLocalControlPacket> ShowLocalControl;

    /** 隐藏装备模型的请求 */
    TBBBRifleInputSlot<FBBBRifleHideLocalControlPacket> HideLocalControl;

    /** 装备挂接完成的通知 */
    TBBBRifleInputSlot<FBBBRifleEquipLocalControlPacket> Equip;

    /** 房主发来的装备挂接完成的通知 */
    TBBBRifleInputSlot<FBBBRifleEquipAuthorityFactPacket> AuthorityEquip;

    /** 开火动作输入 */
    TBBBRifleInputSlot<FBBBRiflePrimaryLocalControlPacket> Fire;

    /** 换弹动作请求 */
    TBBBRifleInputSlot<FBBBRifleSecondaryLocalControlPacket> Reload;

    /** 动画暂时限制输入的通知 */
    TBBBRifleInputSlot<FBBBRifleBlockFireLocalControlPacket> BlockFire;

    /** 动画解除输入限制的通知 */
    TBBBRifleInputSlot<FBBBRifleAllowFireLocalControlPacket> AllowFire;

    /** 动画到达装入帧的通知 */
    TBBBRifleInputSlot<FBBBRifleLoadAmmoLocalControlPacket> LoadMagazine;

    /** 换弹动作结束通知 */
    TBBBRifleInputSlot<FBBBRifleInterruptReloadLocalControlPacket> InterruptReload;

    /** 控制端发来的开火动作序号和版本 */
    TBBBRifleInputSlot<FBBBRifleFireRemoteMessagePacket> RemoteFire;

    /** 控制端发来的换弹开始结果 */
    TBBBRifleInputSlot<FBBBRifleReloadStartRemoteMessagePacket> RemoteReloadStart;

    /** 控制端发来的换弹结束结果和完成标记 */
    TBBBRifleInputSlot<FBBBRifleReloadEndRemoteMessagePacket> RemoteReloadEnd;

    /** 房主发来的开火动作序号和版本 */
    TBBBRifleInputSlot<FBBBRifleFireAuthorityFactPacket> AuthorityFire;

    /** 房主发来的换弹开始结果 */
    TBBBRifleInputSlot<FBBBRifleReloadStartAuthorityFactPacket> AuthorityReloadStart;

    /** 房主发来的换弹结束结果和完成标记 */
    TBBBRifleInputSlot<FBBBRifleReloadEndAuthorityFactPacket> AuthorityReloadEnd;

private:
    friend struct FBBBRifleParseDomainState;
    FBBBRifleInputState() = default;
};
