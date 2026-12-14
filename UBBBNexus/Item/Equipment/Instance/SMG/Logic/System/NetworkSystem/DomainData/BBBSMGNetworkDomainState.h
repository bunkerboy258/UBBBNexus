#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/SMG/Logic/System/NetworkSystem/DomainData/States/BBBSMGNetworkObservationState.h"

/** 记录这一次持有期间各类消息发到了哪个版本 */
struct FBBBSMGNetworkDomainState final
{
    /** @return 当前事实发送基准 */
    const FBBBSMGNetworkObservationState &ReadSMGNetworkObservationState() const
    {
        return ObservationState;
    }

private:
    friend class FBBBSMGNetworkProcessor;
    FBBBSMGNetworkObservationState ObservationState;
};
