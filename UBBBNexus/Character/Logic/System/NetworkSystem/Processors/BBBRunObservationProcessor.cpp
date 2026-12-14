#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/Processors/BBBRunObservationProcessor.h"

#include "BBBWork/UBBBNexus/Character/Network/BBBCharacterNetworkComponent.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/States/BBBCharacterLocomotionState.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/ExternalDomain/States/BBBCharacterNetworkIdentityState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/Context/BBBCharacterNetworkUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBRunNetworkObservationState.h"

void FBBBRunObservationProcessor::Update(
    FBBBCharacterNetworkUpdateContext &Context) const
{
    // 跑步或冲刺状态变化才需要同步 重复状态由上次观察值拦截
    // 先看跑步和冲刺有没有变 按住同一个键不需要反复上报
    if (Context.RunObservationState.LastObservedRun.IsSet()
        && Context.RunObservationState.LastObservedSprint.IsSet()
        && Context.RunObservationState.LastObservedRun.GetValue() == Context.LocomotionState.bRun
        && Context.RunObservationState.LastObservedSprint.GetValue() == Context.LocomotionState.bSprint)
    {
        return;
    }

    // 变更一经观察便更新基准 避免后续帧重复提交同一值
    Context.RunObservationState.LastObservedRun = Context.LocomotionState.bRun;
    Context.RunObservationState.LastObservedSprint = Context.LocomotionState.bSprint;

    // 权威端更新复制属性 本机控制的非权威端向服务器提交状态
    if (Context.NetworkIdentityState.bHasAuthority)
    {
        Context.NetworkComponent.ReplicateRunState(
            Context.LocomotionState.bRun,
            Context.LocomotionState.bSprint);
    }

    if (!Context.NetworkIdentityState.bHasAuthority
        && Context.NetworkIdentityState.bLocallyControlled)
    {
        Context.NetworkComponent.ServerSubmitRunState(
            Context.LocomotionState.bRun,
            Context.LocomotionState.bSprint);
    }
}
