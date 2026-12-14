#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/NetworkSystem/DomainData/States/BBBShotgunNetworkObservationState.h"

/** 记录这一次持有期间各类消息发到了哪个版本 */
struct FBBBShotgunNetworkDomainState final
{
    /** @return 当前事实发送基准 */
    const FBBBShotgunNetworkObservationState &ReadShotgunNetworkObservationState() const
    {
        return ObservationState;
    }

private:
    friend class FBBBShotgunNetworkProcessor;
    FBBBShotgunNetworkObservationState ObservationState;
};
