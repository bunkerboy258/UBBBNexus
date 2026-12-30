#pragma once

#include "CoreMinimal.h"

/** 动作领域的当前结果. 动作序号标识一次动作. Revision 用于判断收到的数据是否更新. */
struct FBBBRifleActionState final
{
    /** 弹匣容量 */
    int32 AmmoCapacity = 0;

    /** 当前装填弹药 */
    int32 LoadedAmmo = 0;

    /** 最近一次确认开火的序号 */
    int32 FireSequence = 0;

    /** 镜像首次更新只记录基线. 动作处理不依赖动画是否已播放. */
    bool bHasProcessedFrame = false;
    int32 LastProcessedFireSequence = 0;

    /** 当前换弹流程序号 */
    int32 ReloadSequence = 0;

    /** 开始换弹时的姿势索引 */
    uint8 ReloadPose = 0;
    /** 当前换弹开始时刻 */
    double ReloadStartTime = 0.0;
    /** 本次换弹已实际装入弹匣 */
    bool bMagazineInserted = false;
    /** 发射时的精瞄状态 */
    bool bAimedShot = false;
    /** 发射时的动作时钟 */
    double ShotTime = -1000.0;
    /** 已接收的射击版本 */
    uint64 FireRevision = 0;
    /** 最近一次确认开火的世界时间 */
    float LastFireTimeSeconds = -1000.0f;

    /** 连续射击的下一发计划世界时间 零表示没有活动射击节拍 */
    float NextFireTimeSeconds = 0.0f;

    /** 抬枪时缓存一次按下的截止世界时间 负值表示无待发请求 */
    float PendingPrimaryUntilSeconds = -1.0f;

    /** 动画通知控制的开火限制 不替代弹药与射速检查 */
    bool bFireBlocked = false;

    /** 隐藏装备网格并拒绝新的主动输入 不改变内部生命周期 */
    bool bHide = false;

    /** 最新网格显示结果版本 */
    uint64 VisibilityRevision = 0;

    /** 当前是否处于换弹流程 */
    bool bIsReloading = false;

    /** 本帧是否由装入新弹匣自然完成换弹 */
    bool bReloadCompletedThisFrame = false;

    /** 本帧是否建立持有关系 */
    bool bEquippedThisFrame = false;

    /** 当前已成立动作的顺序 */
    uint64 ActionRevision = 0;

private:
    friend struct FBBBRifleActionDomainState;

    FBBBRifleActionState() = default;
    FBBBRifleActionState(const FBBBRifleActionState &) = default;
    FBBBRifleActionState &operator=(const FBBBRifleActionState &) = default;
};
