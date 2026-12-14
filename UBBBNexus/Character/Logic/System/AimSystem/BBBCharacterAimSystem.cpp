#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/BBBCharacterAimSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/DomainData/Context/BBBAimUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/States/BBBCharacterControlState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/DomainData/BBBAimDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/DomainData/States/BBBAimState.h"

void FBBBCharacterAimSystem::Initialize(
    FBBBAimDomainState &InAimData,
    const FBBBCharacterControlState &InIntentData,
    const FBBBCharacterLifeState &InLife)
{
    AimData = &InAimData;
    ControlData = &InIntentData;
    Life = &InLife;
}

void FBBBCharacterAimSystem::Update()
{
    if (!AimData || !ControlData)
    {
        return;
    }

    // 把本轮需要读的控制输入和要写的瞄准状态交给两个处理器
    FBBBAimUpdateContext Context{AimData->AimState, *ControlData};

    // 先根据角色意图更新瞄准状态
    AimStateProcessor.Update(Context.ControlState, Context.AimState, *Life);

    AimTargetProcessor.Update(Context.ControlState, Context.AimState);

}
