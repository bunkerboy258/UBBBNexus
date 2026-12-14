#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/BBBCharacterNetworkSystem.h"

#include "BBBWork/UBBBNexus/Character/Config/Network/BBBNetworkConfig.h"
#include "BBBWork/UBBBNexus/Character/Network/BBBCharacterNetworkComponent.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/DomainData/Context/BBBCharacterNetworkUpdateContext.h"

void FBBBCharacterNetworkSystem::Initialize(
    FBBBCharacterRuntimeData &InRuntimeData,
    UBBBCharacterNetworkComponent &InNetworkComponent,
    const FBBBCharacterNetworkConfig &InNetworkConfig)
{
    RuntimeData = &InRuntimeData;
    NetworkComponent = &InNetworkComponent;
    NetworkConfig = &InNetworkConfig;
}

void FBBBCharacterNetworkSystem::Update()
{
    // 依赖尚未完成装配时保持无副作用 避免访问未绑定的运行时数据或传输组件
    if (!RuntimeData || !NetworkComponent || !NetworkConfig)
    {
        return;
    }

    const FBBBCharacterNetworkIdentityState &NetworkIdentityState =
        RuntimeData->External.ReadNetworkIdentityState();

    // 上下文只聚合已经生成的黑板状态 网络系统只观察状态不生成玩法事实
    FBBBCharacterNetworkUpdateContext Context{
        RuntimeData->Network.AimObservationState,
        RuntimeData->Network.RunObservationState,
        RuntimeData->Network.SlideObservationState,
        NetworkIdentityState,
        RuntimeData->External.ReadWorldState(),
        RuntimeData->Aim.ReadAimState(),
        RuntimeData->Locomotion.ReadLocomotionState(),
        *NetworkConfig,
        *NetworkComponent,
        RuntimeData->Network.InteractionObservationState,
        RuntimeData->Interaction.ReadInteractionSelectionState(),
        *RuntimeData};

    // 下面各项分别和上次发送的结果比较 一项变化不需要重发整个人物
    InteractionObservationProcessor.Update(Context);
    AppearanceObservationProcessor.Update(Context);
    DamageObservationProcessor.Update(Context);
    LifeObservationProcessor.Update(Context);
    StaminaObservationProcessor.Update(Context);
    RagdollObservationProcessor.Update(Context);
    RescueObservationProcessor.Update(Context);
    PickupObservationProcessor.Update(Context);
    if (!NetworkIdentityState.bHasAuthority && !NetworkIdentityState.bLocallyControlled)
    {
        return;
    }

    // 固定处理顺序先观察瞄准状态再观察跑步状态
    AimObservationProcessor.Update(Context);
    RunObservationProcessor.Update(Context);
    SlideObservationProcessor.Update(Context);
    AccelerationObservationProcessor.Update(Context);
}
