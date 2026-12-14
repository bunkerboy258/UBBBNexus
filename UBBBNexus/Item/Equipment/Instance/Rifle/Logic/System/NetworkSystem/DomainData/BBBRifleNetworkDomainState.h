#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/NetworkSystem/DomainData/States/BBBRifleNetworkObservationState.h"

/** 保存网络发布进度. 同一动作的动画播放进度由动画领域独立维护. */
struct FBBBRifleNetworkDomainState final
{
    /** @return 当前事实发送基准 */
    const FBBBRifleNetworkObservationState &ReadRifleNetworkObservationState() const
    {
        return ObservationState;
    }

private:
    friend class FBBBRifleNetworkProcessor;

    /** 由网络处理器维护的发布记录 */
    FBBBRifleNetworkObservationState ObservationState;
};
