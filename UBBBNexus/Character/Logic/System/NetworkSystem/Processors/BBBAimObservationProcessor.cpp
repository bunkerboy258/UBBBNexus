#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/Processors/BBBAimObservationProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/States/BBBCharacterLocomotionState.h"

#include "BBBWork/UBBBNexus/Character/Config/Network/BBBNetworkConfig.h"
#include "BBBWork/UBBBNexus/Character/Network/BBBCharacterNetworkComponent.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/DomainData/States/BBBAimState.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/ExternalDomain/States/BBBCharacterNetworkIdentityState.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/ExternalDomain/States/BBBCharacterWorldState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/Context/BBBCharacterNetworkUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/States/BBBAimNetworkObservationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"

void FBBBAimObservationProcessor::Update(FBBBCharacterNetworkUpdateContext &Context) const
{
    // 只投影本次需要复制的字段 避免观察流程改变领域瞄准状态
    FBBBReplicatedAimState ReplicatedAimState;
    ReplicatedAimState.bIsAiming = Context.AimState.bIsAiming;
    ReplicatedAimState.bFire = Context.Data.Parse.ReadControlState().bFire;
    ReplicatedAimState.bShouldered = Context.LocomotionState.bShouldered;
    ReplicatedAimState.AimTargetWorld = Context.AimState.AimTargetWorld;
    ReplicatedAimState.PoseAimTargetWorld = Context.AimState.PoseAimTargetWorld;

    // 首次观测立即发送 瞄准开关变化优先于周期节流
    bool bShouldTransmit = !Context.AimObservationState.LastObservedAim.IsSet();
    if (Context.AimObservationState.LastObservedAim.IsSet())
    {
        const FBBBReplicatedAimState &Previous = Context.AimObservationState.LastObservedAim.GetValue();
        bShouldTransmit = Previous.bIsAiming != ReplicatedAimState.bIsAiming;
        bShouldTransmit |= Previous.bFire != ReplicatedAimState.bFire || Previous.bShouldered != ReplicatedAimState.bShouldered;
        // 上传使用不可靠 RPC 静止时重复当前结果 以免丢失最后一次松键
        bShouldTransmit |= !Context.NetworkIdentityState.bHasAuthority
            && Context.WorldState.WorldTimeSeconds - Context.AimObservationState.LastAimUploadTime >= 0.30f;

        const bool bIntervalElapsed = Context.WorldState.WorldTimeSeconds
            - Context.AimObservationState.LastAimUploadTime
            >= Context.NetworkConfig.AimUploadInterval;
        const bool bTargetChanged = !FVector(Previous.AimTargetWorld).Equals(
            FVector(ReplicatedAimState.AimTargetWorld),
            0.5f);
        const bool bPoseChanged = !FVector(Previous.PoseAimTargetWorld).Equals(ReplicatedAimState.PoseAimTargetWorld, 0.5f);
        bShouldTransmit |= bIntervalElapsed && (bTargetChanged || bPoseChanged);
    }

    // 只在发送条件成立时推进快照和时间 保证间隔从上次实际提交计算
    // 本地每帧都能转动视角 这里只在达到发送条件时把新朝向交给网络组件
    if (!bShouldTransmit)
    {
        return;
    }

    Context.AimObservationState.LastObservedAim = ReplicatedAimState;
    Context.AimObservationState.LastAimUploadTime = Context.WorldState.WorldTimeSeconds;

    // 权威端更新复制属性 本机控制的非权威端向服务器提交状态
    if (Context.NetworkIdentityState.bHasAuthority)
    {
        Context.NetworkComponent.ReplicateAimState(ReplicatedAimState);
    }

    if (!Context.NetworkIdentityState.bHasAuthority
        && Context.NetworkIdentityState.bLocallyControlled)
    {
        Context.NetworkComponent.ServerSubmitAimState(ReplicatedAimState);
    }
}
