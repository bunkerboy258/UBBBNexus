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
    // 接收侧已取得对方的移动事实 不把平滑误差当作新的转身输入
    if (Context.bRestoreFacts)
    {
        State.Acceleration = State.RestoredAcceleration;
        State.MovementInput = State.RestoredMovementInput;
        const FVector Target = Context.RuntimeData.Aim.ReadAimState().PoseAimTargetWorld;
        const FVector Direction = Target - Context.Character.GetPawnViewLocation();
        State.FacingWorld = State.bShouldered && !Target.IsNearlyZero() && !Target.ContainsNaN() && Direction.SizeSquared() > 1.0
            ? Direction.Rotation() : Context.Character.GetActorRotation();
        State.bJumpRequested = Context.Movement.IsFalling() && Context.Movement.Velocity.Z > 60.0f;
    }
}
