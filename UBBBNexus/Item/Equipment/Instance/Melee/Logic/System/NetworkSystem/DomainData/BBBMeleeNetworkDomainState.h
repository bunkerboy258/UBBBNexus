#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/NetworkSystem/DomainData/States/BBBMeleeNetworkObservationState.h"

/** 记录这一次持有期间各类消息发到了哪个版本 */
struct FBBBMeleeNetworkDomainState final
{
    /** @return 当前事实发送基准 */
    const FBBBMeleeNetworkObservationState &ReadMeleeNetworkObservationState() const
    {
        return ObservationState;
    }

private:
    friend class FBBBMeleeNetworkProcessor;
    FBBBMeleeNetworkObservationState ObservationState;
};
