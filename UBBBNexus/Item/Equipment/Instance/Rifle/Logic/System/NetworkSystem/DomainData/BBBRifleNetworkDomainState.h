#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/NetworkSystem/DomainData/States/BBBRifleNetworkObservationState.h"

/** 记录这一次持有期间各类消息发到了哪个版本 */
struct FBBBRifleNetworkDomainState final
{
    /** @return 当前事实发送基准 */
    const FBBBRifleNetworkObservationState &ReadRifleNetworkObservationState() const
    {
        return ObservationState;
    }

private:
    friend class FBBBRifleNetworkProcessor;
    FBBBRifleNetworkObservationState ObservationState;
};
