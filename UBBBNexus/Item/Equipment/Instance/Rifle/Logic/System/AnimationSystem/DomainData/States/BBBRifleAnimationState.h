#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimationFacts.h"

/** 保存手部姿势和已表现的动作序号. 同一个动作持续多帧时不重复启动蒙太奇. */
struct FBBBRifleAnimationState final
{
    /** 游戏线程计算的握持与瞄准目标 */
    FBBBEquipmentAnimationFacts Pose;

    /** 是否已经发布初始快照 */
    bool bInitialized = false;

    /** 最近已经表现的开火次数 */
    int32 FireSequence = 0;

    /** 这一串连续射击的发数 */
    int32 BurstCount = 0;
    /** 上一发的动作时钟 */
    double PreviousShotTime = -1000.0;
    /** 本次冲量选择的姿势 */
    int32 RecoilIndex = INDEX_NONE;

    /** 最近已经表现的换弹序号 */
    int32 ReloadSequence = 0;

    /** 最近已经表现的换弹状态 */
    bool bIsReloading = false;

private:
    friend struct FBBBRifleAnimationDomainState;
    FBBBRifleAnimationState() = default;
};
