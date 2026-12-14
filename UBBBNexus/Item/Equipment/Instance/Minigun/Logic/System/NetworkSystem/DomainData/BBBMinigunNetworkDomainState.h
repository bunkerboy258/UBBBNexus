#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/System/NetworkSystem/DomainData/States/BBBMinigunNetworkObservationState.h"

/** 记录这一次持有期间各类消息发到了哪个版本 */
struct FBBBMinigunNetworkDomainState final
{
    /** @return 当前事实发送基准 */
    const FBBBMinigunNetworkObservationState &ReadMinigunNetworkObservationState() const
    {
        return ObservationState;
    }

private:
    friend class FBBBMinigunNetworkProcessor;
    FBBBMinigunNetworkObservationState ObservationState;
};
