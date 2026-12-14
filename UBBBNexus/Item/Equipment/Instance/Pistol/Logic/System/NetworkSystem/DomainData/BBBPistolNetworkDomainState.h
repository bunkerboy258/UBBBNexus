#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/NetworkSystem/DomainData/States/BBBPistolNetworkObservationState.h"

/** 记录这一次持有期间各类消息发到了哪个版本 */
struct FBBBPistolNetworkDomainState final
{
    /** @return 当前事实发送基准 */
    const FBBBPistolNetworkObservationState &ReadPistolNetworkObservationState() const
    {
        return ObservationState;
    }

private:
    friend class FBBBPistolNetworkProcessor;
    FBBBPistolNetworkObservationState ObservationState;
};
