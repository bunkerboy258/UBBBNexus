#pragma once

#include "CoreMinimal.h"

/** 当前持有代次中已提交给网络组件的状态. 记录用于变化检测 不代表对端已确认收到. */
struct FBBBRifleNetworkObservationState final
{
    /** 发布记录所属的持有代次 */
    uint64 Generation = 0;

    /** 已发布本次持有的基准 */
    bool bPublished = false;

    /** 已发送的网格隐藏事实 */
    bool bHide = false;

    /** 上次发布的主动作序号 */
    int32 FireSequence = 0;

    /** 上次发布的换弹序号 */
    int32 ReloadSequence = 0;

    /** 上次发布时是否仍处于换弹区间 */
    bool bReloading = false;
    /** 已发送的装入阶段 */
    bool bInserted = false;

private:
    friend struct FBBBRifleNetworkDomainState;
    FBBBRifleNetworkObservationState() = default;
};
