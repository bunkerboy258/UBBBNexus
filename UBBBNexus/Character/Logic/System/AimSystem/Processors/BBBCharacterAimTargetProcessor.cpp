#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/Processors/BBBCharacterAimTargetProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/States/BBBCharacterControlState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/DomainData/States/BBBAimState.h"

void FBBBCharacterAimTargetProcessor::Update(
    const FBBBCharacterControlState &Control, FBBBAimState &State) const
{
    // 分开保留玩法目标和摆姿势用的目标 两个点都用世界坐标
    State.AimTargetWorld = Control.AimTargetWorld;
    State.PoseAimTargetWorld = Control.PoseAimTargetWorld;
}
