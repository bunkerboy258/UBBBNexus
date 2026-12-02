#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/BBBCharacterAimSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/States/BBBCharacterLifeState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/DomainData/Context/BBBAimUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/States/BBBCharacterControlState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/DomainData/BBBAimDomainState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/DomainData/States/BBBAimState.h"

void FBBBCharacterAimSystem::Initialize(
    ABBBCharacter &InCharacter,
    FBBBAimDomainState &InAimData,
    const FBBBCharacterControlState &InIntentData,
    const FBBBCharacterLifeState &InLife)
{
    Character = &InCharacter;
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

    // 在局部状态中完成本帧计算后再统一提交
    FBBBAimUpdateContext Context{AimData->AimState, *ControlData};

    // 先根据角色意图更新瞄准状态
    AimStateProcessor.Update(Context.ControlState, Context.AimState, *Life);

    AimTargetProcessor.Update(*Character, Context.ControlState, Context.AimState, Life->bActionsAllowed);

}
