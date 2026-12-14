#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/NetworkSystem/DomainData/States/BBBRevolverNetworkObservationState.h"

/** 记录这一次持有期间各类消息发到了哪个版本 */
struct FBBBRevolverNetworkDomainState final
{
    /** @return 当前事实发送基准 */
    const FBBBRevolverNetworkObservationState &ReadRevolverNetworkObservationState() const
    {
        return ObservationState;
    }

private:
    friend class FBBBRevolverNetworkProcessor;
    FBBBRevolverNetworkObservationState ObservationState;
};
