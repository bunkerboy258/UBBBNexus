#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/LMG/Logic/System/NetworkSystem/DomainData/States/BBBLMGNetworkObservationState.h"

/** 记录这一次持有期间各类消息发到了哪个版本 */
struct FBBBLMGNetworkDomainState final
{
    /** @return 当前事实发送基准 */
    const FBBBLMGNetworkObservationState &ReadLMGNetworkObservationState() const
    {
        return ObservationState;
    }

private:
    friend class FBBBLMGNetworkProcessor;
    FBBBLMGNetworkObservationState ObservationState;
};
