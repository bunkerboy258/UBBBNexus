#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/Processors/BBBCharacterMovementFactProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/DomainData/Context/BBBCharacterMovementFactContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

void FBBBCharacterMovementFactProcessor::Update(FBBBCharacterMovementFactContext &Context) const
{
    auto &State = Context.RuntimeData.Locomotion.LocomotionState;
    const auto &Control = Context.RuntimeData.Parse.ReadControlState();
    State.Acceleration = Context.Movement.GetCurrentAcceleration();
    State.MovementInput = Control.MoveWorld;
    State.FacingWorld = Control.FacingWorld;
    // 镜像没有对方的按键输入 用收到的加速度和移动方向 本地朝向读角色本身
    if (Context.bRestoreFacts)
    {
        State.Acceleration = State.RestoredAcceleration;
        State.MovementInput = State.RestoredMovementInput;
        State.FacingWorld = Context.Character.GetActorRotation();
    }
}
