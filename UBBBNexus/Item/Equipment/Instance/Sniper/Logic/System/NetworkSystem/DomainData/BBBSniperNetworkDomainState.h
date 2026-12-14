#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/NetworkSystem/DomainData/States/BBBSniperNetworkObservationState.h"

/** 记录这一次持有期间各类消息发到了哪个版本 */
struct FBBBSniperNetworkDomainState final
{
    /** @return 当前事实发送基准 */
    const FBBBSniperNetworkObservationState &ReadSniperNetworkObservationState() const
    {
        return ObservationState;
    }

private:
    friend class FBBBSniperNetworkProcessor;
    FBBBSniperNetworkObservationState ObservationState;
};
