#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterRecoilState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterWeaponHandlingState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimInstance.h"
#include "Animation/AimOffsetBlendSpace.h"
#include "Animation/AnimClassInterface.h"
#include "AnimDistanceMatchingLibrary.h"
#include "AnimExecutionContextLibrary.h"
#include "AnimNodes/AnimNode_SequenceEvaluator.h"
#include "SequenceEvaluatorLibrary.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNode_AssetPlayerBase.h"
#include "Animation/AnimNode_StateMachine.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/Skeleton.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBLocomotionAnimSet.h"

namespace
{
const FName DistanceCurve(TEXT("Distance"));

/** 短按尚未迈出第一步时直接收回待机 */
bool NeedsBrakeStep(const FBBBGroundMotion &Motion, float MaxSpeed)
{
    return !Motion.bReset && Motion.ReleaseSpeed >= FMath::Clamp(MaxSpeed * 0.8f, 85.0f, 150.0f);
}

FSequenceEvaluatorReference AsEvaluator(const FAnimNodeReference &Node)
{
    EAnimNodeReferenceConversionResult Result;
    return USequenceEvaluatorLibrary::ConvertToSequenceEvaluator(Node, Result);
}

void SetGroundSequence(const FAnimNodeReference &Node, UAnimSequence *Sequence)
{
    const auto Player = AsEvaluator(Node);
    USequenceEvaluatorLibrary::SetSequence(Player, Sequence);
    USequenceEvaluatorLibrary::SetExplicitTime(Player, 0.0f);
}

void MatchRemaining(const FSequenceEvaluatorReference &Player, float Remaining)
{
    const float Previous = USequenceEvaluatorLibrary::GetAccumulatedTime(Player);
    UAnimDistanceMatchingLibrary::DistanceMatchToTarget(Player, Remaining, DistanceCurve);
    if (USequenceEvaluatorLibrary::GetAccumulatedTime(Player) < Previous)
    {
        USequenceEvaluatorLibrary::SetExplicitTime(Player, Previous);
    }
}

EBBBLocomotionDirection8 Direction4ToDirection8(const EBBBLocomotionDirection4 Dir4)
{
    switch (Dir4)
    {
    case EBBBLocomotionDirection4::Left:     return EBBBLocomotionDirection8::Left;
    case EBBBLocomotionDirection4::Right:    return EBBBLocomotionDirection8::Right;
    case EBBBLocomotionDirection4::Backward: return EBBBLocomotionDirection8::Backward;
    case EBBBLocomotionDirection4::Forward:
    default:                                 return EBBBLocomotionDirection8::Forward;
    }
}

UAnimSequence *PickDirection(const FBBBLocomotionDirectional8 &Clips, float Angle)
{
    if (Clips.HasDiagonals())
    {
        return Clips.Select(UBBBLocomotionAnimSet::SelectDirection8(Angle, EBBBLocomotionDirection8::Forward, 0.0f));
    }
    if (!Clips.Backward)
    {
        if (FMath::Abs(Angle) > 22.5f)
        {
            return Clips.Select(Angle < 0.0f ? EBBBLocomotionDirection8::ForwardLeft : EBBBLocomotionDirection8::ForwardRight);
        }
        return Clips.Forward.Get();
    }
    return Clips.Select(Direction4ToDirection8(UBBBLocomotionAnimSet::SelectDirection4(Angle, EBBBLocomotionDirection4::Forward, 0.0f)));
}
}

bool UBBBAnimInstance::IsFacingWithinAimCone(const float MaxAngleDegrees) const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const float DeltaYaw = FMath::Abs(FMath::FindDeltaAngleDegrees(
        Main->SourceActorRotation.Yaw,
        Main->SourceFacingWorld.Yaw));
    return DeltaYaw <= FMath::Max(MaxAngleDegrees, 0.0f);
}

UAimOffsetBlendSpace *UBBBAnimInstance::GetCurrentAimOffset() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    if (!Set)
    {
        return nullptr;
    }
    if (Main->bSourceCrouching && Set->CrouchAimOffset)
    {
        return Set->CrouchAimOffset.Get();
    }
    return Set->AimOffset.Get();
}

UAnimSequence *UBBBAnimInstance::SelectIdleSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    if (!Set)
    {
        return nullptr;
    }
    const bool bCombatAim = Main->IsCombatAimPose();
    if (Main->bSourceCrouching)
    {
        if (bCombatAim && Set->CrouchAimIdle)
        {
            return Set->CrouchAimIdle.Get();
        }
        if (Set->CrouchIdle)
        {
            return Set->CrouchIdle.Get();
        }
    }
    if (bCombatAim && Set->AimIdle)
    {
        return Set->AimIdle.Get();
    }
    return Set->StandIdle.Get();
}

UAnimSequence *UBBBAnimInstance::SelectStartSequence() const
{
    const auto *Set = SourceLocomotionAnimSet.Get();
    if (!Set)
    {
        return nullptr;
    }
    const bool bAim = IsCombatAimPose();
    const auto &Clips = bSourceCrouching ? (bAim && Set->CrouchAimStarts.Forward ? Set->CrouchAimStarts : Set->CrouchStarts)
        : IsSprinting() ? Set->SprintStarts
        : IsRunning() ? (bAim && Set->JogAimStarts.Forward ? Set->JogAimStarts : Set->JogStarts)
        : bAim && Set->AimWalkStarts.Forward ? Set->AimWalkStarts : Set->WalkStarts;
    return PickDirection(Clips, Ground.InputAngle);
}

UAnimSequence *UBBBAnimInstance::SelectCycleSequence() const
{
    const auto *Main = GetBBBMainAnimInstanceThreadSafe();
    const auto *Set = Main->SourceLocomotionAnimSet.Get();
    if (!Set)
    {
        return nullptr;
    }
    // 高速制动还在循环段时保留离键前的步态 提枪不能把冲刺切成慢走
    const bool bCoastingSprint = !Main->Ground.bDriven && Main->Ground.bReleasedSprint && Main->Ground.Speed > 3.0f;
    if (IsSprinting() || IsSliding() || bCoastingSprint)
    {
        return PickDirection(Set->SprintCycles, Main->Ground.VelocityAngle);
    }
    const bool bAim = IsCombatAimPose();
    const auto &Clips = Main->bSourceCrouching ? (bAim && Set->CrouchAimCycles8.Forward ? Set->CrouchAimCycles8 : Set->CrouchCycles8)
        : IsRunning() ? (bAim && Set->JogAimCycles.Forward ? Set->JogAimCycles : Set->JogCycles)
        : bAim && Set->AimWalkCycles.Forward ? Set->AimWalkCycles : Set->WalkCycles;
    return Clips.Select(Main->Ground.Direction);
}

float UBBBAnimInstance::GetCycleReferenceSpeed() const
{
    const auto *Set = SourceLocomotionAnimSet.Get();
    if (!Set)
    {
        return 1.0f;
    }
    if (const UAnimSequence *Cycle = SelectCycleSequence())
    {
        const float AuthoredSpeed = Cycle->EvaluateCurveData(TEXT("GroundSpeed"), 0.0f);
        if (AuthoredSpeed > 1.0f)
        {
            return AuthoredSpeed;
        }
    }
    const float Reference = bSourceCrouching ? Set->CrouchRefSpeed : IsSprinting() ? Set->SprintRefSpeed
        : IsRunning() ? Set->JogRefSpeed : IsCombatAimPose() ? Set->AimWalkRefSpeed : Set->WalkRefSpeed;
    return FMath::Max(Reference, 1.0f);
}

float UBBBAnimInstance::GetCycleStartTime() const
{
    const UAnimSequence *Sequence = SelectCycleSequence();
    if (!Sequence || Ground.bReset)
    {
        return 0.0f;
    }
    // 采样上一帧真实脚相位 再扣除目标片段首帧相位
    const float Previous = GetCurveValue(TEXT("StridePhase"));
    const float Start = Sequence->EvaluateCurveData(TEXT("StridePhase"), 0.0f);
    return FMath::Frac(2.0f + Previous - Start) * Sequence->GetPlayLength();
}

float UBBBAnimInstance::GetCyclePlayRate() const
{
    return FMath::Clamp(Ground.Speed / GetCycleReferenceSpeed(), 0.76f, 1.42f);
}

float UBBBAnimInstance::GetStrideScale() const
{
    const int32 Index = GetStateMachineIndex(TEXT("Grounded"));
    if (Index == INDEX_NONE || GetCurrentStateName(Index) != TEXT("Cycle") || !Ground.bDriven)
    {
        return 1.0f;
    }
    return FMath::Clamp(Ground.Speed / (GetCycleReferenceSpeed() * GetCyclePlayRate()), 0.74f, 1.26f);
}

FVector UBBBAnimInstance::GetStrideDirection() const
{
    return SourceMeshWorldTransform.InverseTransformVectorNoScale(SourceVelocity.GetSafeNormal2D()).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
}

float UBBBAnimInstance::GetFootPlacementAlpha() const
{
    return bSourceMovingOnGround && !Ground.bReset && !bSourceSliding && SourceLifePhase == EBBBCharacterLifePhase::Alive
        && SourcePhysicalPhase == EBBBCharacterPhysicalPhase::Animated ? 1.0f : 0.0f;
}

bool UBBBAnimInstance::ShouldUseOrientationWarping() const
{
    return (Ground.bDriven || Ground.Speed > 5.0f) && bSourceMovingOnGround && !bSourceSliding;
}

bool UBBBAnimInstance::GroundToStart() const
{
    return Ground.bDriven && Ground.Speed < FMath::Max(85.0f, SourceMaxSpeed * 0.38f) && Ground.DrivenSeconds < 0.15f;
}

bool UBBBAnimInstance::GroundToCycle() const
{
    if (!Ground.bDriven || GroundToPivot())
    {
        return false;
    }
    const int32 Index = GetStateMachineIndex(TEXT("Grounded"));
    const FName State = Index != INDEX_NONE ? GetCurrentStateName(Index) : NAME_None;
    if (State == TEXT("Start") || State == TEXT("Pivot"))
    {
        const auto *Machine = GetStateMachineInstance(Index);
        const float Elapsed = Machine ? Machine->GetCurrentStateElapsedTime() : 0.0f;
        return Ground.bReset || IsNestedStateSequenceNearlyDone(TEXT("Grounded"), State, 0.085f)
            || (Elapsed >= 0.24f && Ground.Speed >= SourceMaxSpeed * 0.94f && (!IsSprinting() || Ground.Speed > GetCycleReferenceSpeed()))
            || Elapsed > (State == TEXT("Pivot") ? 0.50f : 0.42f);
    }
    return !GroundToStart();
}

bool UBBBAnimInstance::GroundToStop() const
{
    if (Ground.bDriven || !NeedsBrakeStep(Ground, SourceMaxSpeed))
    {
        return false;
    }

    // 超出实拍步速时先沿当前步态减速 让支撑脚走完蹬地段
    return !Ground.bReleasedSprint || Ground.Speed <= GetCycleReferenceSpeed() * 0.94f;
}

const UAnimationAsset *UBBBAnimInstance::GroundAsset() const
{
    const int32 Index = GetStateMachineIndex(TEXT("Grounded"));
    const auto *Machine = Index != INDEX_NONE ? GetStateMachineInstance(Index) : nullptr;
    const auto *Player = Machine ? GetRelevantAssetPlayerInterfaceFromState(Index, Machine->GetCurrentState()) : nullptr;
    return Player ? Player->GetAnimAsset() : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectStanceSequence() const
{
    const auto *Set = SourceLocomotionAnimSet.Get();
    if (!Set || !bSourceHasMuzzle)
    {
        return nullptr;
    }
    if (bSourceCrouching)
    {
        return IsCombatAimPose() ? Set->CrouchRaise.Get() : Set->CrouchLower.Get();
    }
    return IsCombatAimPose() ? Set->StandRaise.Get() : Set->StandLower.Get();
}

bool UBBBAnimInstance::GroundToStance() const
{
    if (Ground.bDriven || Ground.bReset || Ground.Speed > 12.0f || !SelectStanceSequence())
    {
        return false;
    }
    const int32 Index = GetStateMachineIndex(TEXT("Grounded"));
    const auto *Machine = Index != INDEX_NONE ? GetStateMachineInstance(Index) : nullptr;
    if (!Machine || Machine->GetCurrentStateElapsedTime() <= 0.0f)
    {
        return false;
    }
    const auto *Set = SourceLocomotionAnimSet.Get();
    const UAnimationAsset *Previous = GroundAsset();
    if (GetCurrentStateName(Index) == TEXT("Stop"))
    {
        // 只有先选中放松收步 后按瞄准时才需补举枪
        return Previous && Ground.bReleasedSprint && IsCombatAimPose() && !bSourceCrouching
            && (Previous == Set->SprintStops.Forward.Get() || Previous == Set->SprintStopsRightUp.Forward.Get());
    }
    if (IsCombatAimPose())
    {
        return Previous == (bSourceCrouching ? Set->CrouchIdle.Get() : Set->StandIdle.Get());
    }
    return Previous == (bSourceCrouching ? Set->CrouchAimIdle.Get() : Set->AimIdle.Get());
}

void UBBBAnimInstance::SetupGroundStance(const FAnimUpdateContext &Context, const FAnimNodeReference &Node)
{
    SetGroundSequence(Node, SelectStanceSequence());
}

void UBBBAnimInstance::UpdateGroundStance(const FAnimUpdateContext &Context, const FAnimNodeReference &Node)
{
    const auto Player = AsEvaluator(Node);
    if (const auto *Sequence = USequenceEvaluatorLibrary::GetSequence(Player))
    {
        const float Duration = IsCombatAimPose() ? 0.26f : 0.36f;
        USequenceEvaluatorLibrary::AdvanceTime(Context, Player, Sequence->GetPlayLength() / Duration);
    }
}

bool UBBBAnimInstance::GroundToIdle() const
{
    if (Ground.bDriven)
    {
        return false;
    }
    const int32 Index = GetStateMachineIndex(TEXT("Grounded"));
    if (Index != INDEX_NONE && GetCurrentStateName(Index) == TEXT("Stance"))
    {
        const auto *Machine = GetStateMachineInstance(Index);
        return Ground.bReset || !Machine || (Machine->GetCurrentStateElapsedTime() > 0.0f && GroundAsset() != SelectStanceSequence())
            || IsNestedStateSequenceNearlyDone(TEXT("Grounded"), TEXT("Stance"), 0.04f);
    }
    if (!NeedsBrakeStep(Ground, SourceMaxSpeed))
    {
        return true;
    }
    if (Ground.Speed >= 3.0f)
    {
        return false;
    }

    // 徒手跑停先落脚后起身 双脚着地时骨盆仍处于最低点
    const bool bRecovering = SourceItemType == EBBBItemType::Misc && (Ground.bReleasedSprint || Ground.bReleasedRun);
    const bool bSettled = !bRecovering && GetCurveValue(DistanceCurve) >= 0.0f
        && GetCurveValue(TEXT("FootSpeed_L")) < 55.0f && GetCurveValue(TEXT("FootSpeed_R")) < 55.0f;
    return (bSettled && Index != INDEX_NONE && GetCurrentStateName(Index) == TEXT("Stop"))
        || IsNestedStateSequenceNearlyDone(TEXT("Grounded"), TEXT("Stop"), 0.075f);
}

bool UBBBAnimInstance::GroundToPivot() const
{
    return Ground.bReversing && SelectPivotSequence() != nullptr;
}

bool UBBBAnimInstance::IsNestedStateSequenceNearlyDone(
    const FName MachineName,
    const FName StateName,
    const float RemainingThreshold,
    const float MaxElapsedSeconds) const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const int32 MachineIndex = Main->GetStateMachineIndex(MachineName);
    if (MachineIndex == INDEX_NONE)
    {
        return false;
    }
    if (Main->GetCurrentStateName(MachineIndex) != StateName)
    {
        return false;
    }
    const FAnimNode_StateMachine *Machine = Main->GetStateMachineInstance(MachineIndex);
    if (!Machine || Machine->GetCurrentStateElapsedTime() < 0.04f)
    {
        return false;
    }
    const FBakedAnimationStateMachine *Desc = Main->GetStateMachineInstanceDesc(MachineName);
    if (!Desc)
    {
        return false;
    }
    const int32 StateIndex = Desc->FindStateIndex(StateName);
    if (StateIndex == INDEX_NONE)
    {
        return false;
    }
    const FAnimNode_AssetPlayerRelevancyBase *Player =
        Main->GetRelevantAssetPlayerInterfaceFromState(MachineIndex, StateIndex);
    if (!Player)
    {
        return true;
    }
    const float Length = Player->GetCurrentAssetLength();
    if (Length <= UE_KINDA_SMALL_NUMBER)
    {
        return true;
    }
    const float Elapsed = Player->GetAccumulatedTime();
    if (MaxElapsedSeconds > UE_KINDA_SMALL_NUMBER && Elapsed >= MaxElapsedSeconds)
    {
        return true;
    }
    return (Length - Elapsed) <= FMath::Max(RemainingThreshold, 0.0f);
}

bool UBBBAnimInstance::IsWeaponReady() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    return Main->bSourceHasMuzzle && !Main->IsSprinting() && !Main->bSourceSliding
        && (Main->bSourceAiming || Main->bSourceFire || Main->FirePoseRemaining > 0.0f) && Main->IsFacingWithinAimCone(65.0f);
}

bool UBBBAnimInstance::IsCombatAimPose() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    if (Main->bSourceSliding || Main->IsSprinting())
    {
        return false;
    }
    return Main->bSourceAiming
        || (Main->bSourceHasMuzzle && (Main->bSourceFire || Main->FirePoseRemaining > 0.0f));
}

bool UBBBAnimInstance::IsRightFootUp() const
{
    return GetCurveValue(TEXT("RightFootUp")) > 0.0f;
}

UAnimSequence *UBBBAnimInstance::SelectStopSequence() const
{
    const auto *Set = SourceLocomotionAnimSet.Get();
    if (!Set)
    {
        return nullptr;
    }
    // 由摆动半周期决定哪只脚继续前送 避免脚跟抬起时误换支撑脚
    const float Phase = FMath::Frac(GetCurveValue(TEXT("StridePhase")) + 1.0f);
    const bool bRight = Phase < 0.5f;
    const bool bAim = IsCombatAimPose();
    const auto &Clips = bSourceCrouching
        ? (bAim && Set->CrouchAimStops.Forward ? (bRight ? Set->CrouchAimStopsRightUp : Set->CrouchAimStops)
            : (bRight ? Set->CrouchStopsRightUp : Set->CrouchStops))
        : Ground.bReleasedSprint && !(bAim && Set->JogAimStops.Forward)
            ? (bRight ? Set->SprintStopsRightUp : Set->SprintStops)
        : Ground.bReleasedRun || Ground.bReleasedSprint
            ? (bAim && Set->JogAimStops.Forward ? (bRight ? Set->JogAimStopsRightUp : Set->JogAimStops)
                : (bRight ? Set->JogStopsRightUp : Set->JogStops))
        : bAim && Set->AimWalkStops.Forward ? (bRight ? Set->AimWalkStopsRightUp : Set->AimWalkStops)
        : (bRight ? Set->WalkStopsRightUp : Set->WalkStops);
    return PickDirection(Clips, Ground.VelocityAngle);
}

UAnimSequence *UBBBAnimInstance::SelectPivotSequence() const
{
    const auto *Set = SourceLocomotionAnimSet.Get();
    if (!Set)
    {
        return nullptr;
    }
    const bool bRight = IsRightFootUp();
    const auto &Clips = bSourceCrouching ? (bRight && Set->CrouchPivotsRight.Forward ? Set->CrouchPivotsRight : Set->CrouchPivots)
        : IsRunningOrSprinting() ? (bRight && Set->JogPivotsRight.Forward ? Set->JogPivotsRight : Set->JogPivots)
        : (bRight && Set->WalkPivotsRight.Forward ? Set->WalkPivotsRight : Set->WalkPivots);
    return PickDirection(Clips, Ground.InputAngle);
}

void UBBBAnimInstance::SetupGroundStart(const FAnimUpdateContext &Context, const FAnimNodeReference &Node)
{
    SetGroundSequence(Node, SelectStartSequence());
}

void UBBBAnimInstance::UpdateGroundStart(const FAnimUpdateContext &Context, const FAnimNodeReference &Node)
{
    const auto Player = AsEvaluator(Node);
    if (Ground.Travel > 0.01f && Ground.bDriven)
    {
        // 起步准备段几乎没有位移 允许距离采样直接越过准备段
        UAnimDistanceMatchingLibrary::AdvanceTimeByDistanceMatching(Context, Player, Ground.Travel, DistanceCurve, FVector2D::ZeroVector);
        return;
    }
    USequenceEvaluatorLibrary::AdvanceTime(Context, Player);
}

void UBBBAnimInstance::SetupGroundStop(const FAnimUpdateContext &Context, const FAnimNodeReference &Node)
{
    auto *Stop = SelectStopSequence();
    SetGroundSequence(Node, Stop);
    if (!Stop)
    {
        return;
    }

    // 进入帧从制动前的位置取样 当前帧已走过的距离由更新阶段统一推进
    const auto Player = AsEvaluator(Node);
    const float Distance = Ground.StopDistance + Ground.Travel;
    MatchRemaining(Player, FMath::Max(Distance, Ground.ReleaseSpeed * 0.095f));

    // 在已选的制动片段内对齐前一帧的步态 相位只可让动作提前开始
    const float Time = USequenceEvaluatorLibrary::GetAccumulatedTime(Player);
    const float Offset = Stop->EvaluateCurveData(TEXT("StridePhase"), Time) - GetCurveValue(TEXT("StridePhase"));
    const float Cycle = FMath::Clamp(240.0f / Ground.ReleaseSpeed, 0.5f, 1.0f);
    const float Lead = FMath::Clamp((Offset - FMath::RoundToFloat(Offset)) * Cycle, 0.0f, 0.125f);
    USequenceEvaluatorLibrary::SetExplicitTime(Player, FMath::Max(0.0f, Time - Lead));
}

void UBBBAnimInstance::UpdateGroundStop(const FAnimUpdateContext &Context, const FAnimNodeReference &Node)
{
    const auto Player = AsEvaluator(Node);
    if (Ground.StopDistance > 0.2f && Ground.Travel > 0.01f)
    {
        // 只消耗实际制动路程 约束末端曲线变平时的脚部角速度
        UAnimDistanceMatchingLibrary::AdvanceTimeByDistanceMatching(Context, Player, Ground.Travel, DistanceCurve, FVector2D(0.65f, 1.8f));
        return;
    }
    const float Rate = FMath::GetMappedRangeValueClamped(
        FVector2D(85.0f, 680.0f), FVector2D(1.45f, 1.0f), Ground.ReleaseSpeed);
    USequenceEvaluatorLibrary::AdvanceTime(Context, Player, SourceItemType == EBBBItemType::Misc ? FMath::Max(1.35f, Rate) : Rate);
}

void UBBBAnimInstance::SetupGroundPivot(const FAnimUpdateContext &Context, const FAnimNodeReference &Node)
{
    SetGroundSequence(Node, SelectPivotSequence());
    MatchRemaining(AsEvaluator(Node), Ground.PivotDistance);
}

void UBBBAnimInstance::UpdateGroundPivot(const FAnimUpdateContext &Context, const FAnimNodeReference &Node)
{
    const auto Player = AsEvaluator(Node);
    if (Ground.PivotDistance > 0.2f)
    {
        MatchRemaining(Player, Ground.PivotDistance);
        return;
    }
    UpdateGroundStart(Context, Node);
}

UAnimSequence *UBBBAnimInstance::SelectJumpStartSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->JumpStart ? Set->JumpStart.Get() : Set->FallLoop.Get()) : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectFallLoopSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->FallLoop ? Set->FallLoop.Get() : Set->StandIdle.Get()) : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectLandSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->JumpLand ? Set->JumpLand.Get() : Set->StandIdle.Get()) : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectSlideEntrySequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    if (Main && Main->LatchedSlideEntrySequence)
    {
        return Main->LatchedSlideEntrySequence.Get();
    }
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->SlideEntryLeft ? Set->SlideEntryLeft.Get() : Set->SlideLoop.Get()) : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectSlideLoopSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->SlideLoop ? Set->SlideLoop.Get() : Set->CrouchIdle.Get()) : nullptr;
}

UAnimSequence *UBBBAnimInstance::SelectSlideExitSequence() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    if (Main && Main->LatchedSlideExitSequence)
    {
        return Main->LatchedSlideExitSequence.Get();
    }
    const UBBBLocomotionAnimSet *Set = Main ? Main->SourceLocomotionAnimSet.Get() : nullptr;
    return Set ? (Set->SlideExitStandIdle ? Set->SlideExitStandIdle.Get() : Set->StandIdle.Get()) : nullptr;
}

void UBBBAnimInstance::NativeThreadSafeUpdateAnimation(const float DeltaSeconds)
{
    Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

    if (GetBBBMainAnimInstanceThreadSafe() != this || DeltaSeconds <= UE_KINDA_SMALL_NUMBER)
    {
        return;
    }
    const bool bHasMoveInput = Ground.bDriven;
    const auto *MotionSet = SourceLocomotionAnimSet.Get();
    const int32 Machine = GetStateMachineIndex(TEXT("Grounded"));
    const FName State = Machine != INDEX_NONE ? GetCurrentStateName(Machine) : NAME_None;
    const bool bCardinal = MotionSet && !MotionSet->WalkStarts.HasDiagonals()
        && (State == TEXT("Start") || State == TEXT("Pivot") || State == TEXT("Stop"));
    const bool bSprintDiagonal = MotionSet && MotionSet->SprintCycles.ForwardLeft && MotionSet->SprintCycles.ForwardRight;
    const float AuthoredYaw = IsSprinting() ? (bSprintDiagonal && FMath::Abs(Ground.VelocityAngle) > 22.5f
        ? FMath::Sign(Ground.VelocityAngle) * 45.0f : 0.0f)
        : bCardinal ? UBBBLocomotionAnimSet::GetAuthoredAngle4(Ground.Cardinal)
        : UBBBLocomotionAnimSet::GetAuthoredAngle8(Ground.Direction);
    const bool bTurningToIntent = SourceItemType == EBBBItemType::Misc
        && (State == TEXT("Start") || State == TEXT("Pivot"));
    const float TargetWarpAngle = ShouldUseOrientationWarping() && !bTurningToIntent
        ? FMath::Clamp(FMath::FindDeltaAngleDegrees(AuthoredYaw, Ground.VelocityAngle), -45.0f, 45.0f) : 0.0f;
    OrientationWarpingAngle = Ground.bReset ? 0.0f : FMath::FInterpTo(OrientationWarpingAngle, TargetWarpAngle, DeltaSeconds, 15.0f);

    const UBBBLocomotionAnimSet *Set = SourceLocomotionAnimSet.Get();
    const float FacingDeltaYaw = FMath::FindDeltaAngleDegrees(SourceActorRotation.Yaw, SourceFacingWorld.Yaw);
    const float FacingPitch = FMath::Clamp(FMath::UnwindDegrees(SourceFacingWorld.Pitch), -90.0f, 90.0f);
    const bool bCombatAim = IsCombatAimPose();
    const bool bHasAimOffset = Set && ((bSourceCrouching && Set->CrouchAimOffset) || Set->AimOffset);
    const bool bCanAimOffset = bHasAimOffset
        && !bSourceSliding
        && SourceLifePhase == EBBBCharacterLifePhase::Alive
        && SourcePhysicalPhase == EBBBCharacterPhysicalPhase::Animated
        && bCombatAim;
    AimOffsetAlpha = FMath::FInterpTo(AimOffsetAlpha, bCanAimOffset ? 1.0f : 0.0f, DeltaSeconds, 12.0f);
    AimOffsetYaw = FMath::FInterpTo(AimOffsetYaw, bCanAimOffset ? FMath::Clamp(FacingDeltaYaw, -90.0f, 90.0f) : 0.0f, DeltaSeconds, 14.0f);
    AimOffsetPitch = FMath::FInterpTo(AimOffsetPitch, bCanAimOffset ? FacingPitch : 0.0f, DeltaSeconds, 14.0f);

    // 状态进入瞬间锁存一次性过渡序列
    if (Set)
    {
        if (bSourceSliding && !bPreviousSliding)
        {
            const bool bSlideUseRightFoot = IsRightFootUp();
            LatchedSlideEntrySequence = bSlideUseRightFoot
                ? (Set->SlideEntryRight ? Set->SlideEntryRight : Set->SlideEntryLeft)
                : (Set->SlideEntryLeft ? Set->SlideEntryLeft : Set->SlideEntryRight);
        }

        if (!bSourceSliding && bPreviousSliding)
        {
            if (bSourceCrouching || bSourceCrouchRequested)
            {
                LatchedSlideExitSequence = bHasMoveInput ? Set->SlideExitCrouchWalk : Set->SlideExitCrouchIdle;
            }
            else if (!bHasMoveInput)
            {
                LatchedSlideExitSequence = Set->SlideExitStandIdle;
            }
            else if (bSourceRunRequested && !bSourceAiming)
            {
                LatchedSlideExitSequence = Set->SlideExitRun;
            }
            else
            {
                LatchedSlideExitSequence = Set->SlideExitWalk;
            }
        }
    }

    bPreviousSliding = bSourceSliding;
}

UBBBAnimInstance *UBBBAnimInstance::GetBBBMainAnimInstanceThreadSafe() const
{
    // 优先取得骨骼网格上的主动画实例保证链接层读取统一状态
    UBBBAnimInstance *MainAnimInstance = Cast<UBBBAnimInstance>(Blueprint_GetMainAnimInstance());
    if (MainAnimInstance)
    {
        return MainAnimInstance;
    }

    return const_cast<UBBBAnimInstance *>(this);
}

//------------------------------------------------------------------------------

void UBBBAnimInstance::PublishAnimationFacts(
    const FBBBCharacterAnimationFactState &FactState,
    const FBBBCharacterRecoilState &RecoilState, const FBBBCharacterWeaponHandlingState &HandlingState)
{
    bWeaponAnimationBound = FactState.bWeaponAnimationBound;
    PublishedFireSequence = FactState.WeaponFireSequence;
    PublishedSecondsSinceFire = FactState.WeaponSecondsSinceFire;
    SourceLifePhase = FactState.LifePhase;
    SourceLocomotionAnimSet = FactState.LocomotionAnimSet;
    // 角色的移动和动作都更新完再复制到动画实例
    // 动画图从这份数据取值 不需要在求姿势时再去角色身上逐项查
    SourceActorLocation = FactState.ActorLocation;
    SourceActorRotation = FactState.ActorRotation;
    SourceMeshWorldTransform = FactState.MeshWorldTransform;
    SourceVelocity = FactState.Velocity;
    Ground = FactState.Ground;
    FirePoseRemaining = Ground.FireHold;
    SourceFootBaseTranslationDelta = FactState.FootBaseTranslationDelta;
    SourceAcceleration = FactState.Acceleration;
    SourceMaxAcceleration = FactState.MaxAcceleration;
    SourceFacingWorld = FactState.FacingWorld;
    SourceControlRotation = FactState.ControlRotation;
    SourceMovementInput = FactState.MovementInput;
    SourceRecoilAngles = RecoilState.Angles;
    SourceWeaponPoseOffsetAngles = HandlingState.PoseOffsetAngles;
    SourceWeaponAimFollowSpeed = HandlingState.AimFollowSpeed;
    SourceMinTargetDistance = HandlingState.MinTargetDistance;
    SourceWeaponBackwardRecoilStrength = HandlingState.BackwardRecoilStrength;
    SourceWeaponRecoilAnimation = HandlingState.RecoilAnimation.Get();
    SourceMovementMode = FactState.MovementMode;
    bSourceRunning = FactState.bIsRunning;
    bSourceSprinting = FactState.bIsSprinting;
    bSourceSliding = FactState.bIsSliding;
    bSourceCrouchRequested = FactState.bCrouchRequested;
    bSourceRunRequested = FactState.bRunRequested;
    SourceMaxSpeed = FactState.MaxSpeed;
    bSourceMovingOnGround = FactState.bIsMovingOnGround;
    bSourceCrouching = FactState.bIsCrouching;
    GroundDistance = FactState.GroundDistance;
    bSourceAiming = FactState.bIsAiming;
    SourceEquipmentType = FactState.EquipmentType;
    SourceCharacterGripPose = FactState.CharacterGripPose;
    SourceCharacterFireGripPose = FactState.CharacterFireGripPose;
    bSourceFire = FactState.bFire;
    SourceRightHandGripRotationOffset = FactState.RightHandGripRotationOffset;
    SourceItemType = FactState.ItemType;
    SourceAimTargetComponentSpace = FactState.AimTargetComponentSpace;
    SourceMuzzleTransformHandRSpace = FactState.MuzzleTransformHandRSpace;
    bSourceHasMuzzle = FactState.bHasMuzzle;
}

//------------------------------------------------------------------------------

TStaticArray<TObjectPtr<UAnimMontage> *, 5> UBBBAnimInstance::GetMontageContributions()
{
    return {
        &FullBodyMontageContribution,
        &UpperBodyMontageContribution,
        &FullBodyAdditivePreAimMontageContribution,
        &UpperBodyAdditiveMontageContribution,
        &AdditiveHitReactMontageContribution};
}

TStaticArray<const TObjectPtr<UAnimMontage> *, 5> UBBBAnimInstance::GetMontageContributions() const
{
    return {
        &FullBodyMontageContribution,
        &UpperBodyMontageContribution,
        &FullBodyAdditivePreAimMontageContribution,
        &UpperBodyAdditiveMontageContribution,
        &AdditiveHitReactMontageContribution};
}

TObjectPtr<UAnimMontage> *UBBBAnimInstance::FindMontageContribution(const FName SlotName)
{
    if (SlotName == BBBCharacterMontageSlots::FullBody)
    {
        return &FullBodyMontageContribution;
    }

    if (SlotName == BBBCharacterMontageSlots::UpperBody)
    {
        return &UpperBodyMontageContribution;
    }

    if (SlotName == BBBCharacterMontageSlots::FullBodyAdditivePreAim)
    {
        return &FullBodyAdditivePreAimMontageContribution;
    }

    if (SlotName == BBBCharacterMontageSlots::UpperBodyAdditive)
    {
        return &UpperBodyAdditiveMontageContribution;
    }

    if (SlotName == BBBCharacterMontageSlots::AdditiveHitReact)
    {
        return &AdditiveHitReactMontageContribution;
    }


    return nullptr;
}

const TObjectPtr<UAnimMontage> *UBBBAnimInstance::FindMontageContribution(const FName SlotName) const
{
    return const_cast<UBBBAnimInstance *>(this)->FindMontageContribution(SlotName);
}

bool UBBBAnimInstance::RegisterMontageContribution(
    const FName SlotName,
    UAnimMontage *Montage)
{
    TObjectPtr<UAnimMontage> *Contribution = FindMontageContribution(SlotName);
    if (!ensureMsgf(Contribution, TEXT("无法识别角色固定蒙太奇槽位 %s"), *SlotName.ToString()))
    {
        return false;
    }

    if (!Montage)
    {
        *Contribution = nullptr;
        return true;
    }

    bool bContainsSlot = false;
    for (const FSlotAnimationTrack &Track : Montage->SlotAnimTracks)
    {
        if (!ensure(FindMontageContribution(Track.SlotName)))
        {
            return false;
        }
        bContainsSlot |= Track.SlotName == SlotName;
    }

    // 整个动作只启动一次 播放成功后同时登记所有轨道 保留其它组的受击动作
    if (bContainsSlot && Montage_Play(Montage, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, false) > 0.0f)
    {
        for (const FSlotAnimationTrack &Track : Montage->SlotAnimTracks)
        {
            *FindMontageContribution(Track.SlotName) = Montage;
        }
        return true;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("角色蒙太奇注册失败 Slot=%s Montage=%s"),
        *SlotName.ToString(),
        *GetNameSafe(Montage));
    return false;
}

void UBBBAnimInstance::ClearMontageContributions()
{
    for (TObjectPtr<UAnimMontage> *Contribution : GetMontageContributions())
    {
        *Contribution = nullptr;
    }
}

void UBBBAnimInstance::UpdateMontageContributions()
{
    for (TObjectPtr<UAnimMontage> *Contribution : GetMontageContributions())
    {
        if (!Contribution->Get())
        {
            continue;
        }

        // 暂停的攀爬尾姿仍属于状态过渡 不能按停止推进清除
        if (Montage_IsActive(Contribution->Get()))
        {
            continue;
        }

        *Contribution = nullptr;
    }
}

//------------------------------------------------------------------------------

UBBBEquipmentAnimInstance *UBBBAnimInstance::TryGetWeaponAnimInstance() const
{
    // 武器动画实例允许为空未装备时由调用方获得默认回退
    return GetBBBMainAnimInstanceThreadSafe()->WeaponAnimInstance.Get();
}

UAnimSequence *UBBBAnimInstance::GetCharacterGripPose() const
{
    return GetBBBMainAnimInstanceThreadSafe()->SourceCharacterGripPose.Get();
}

FTransform UBBBAnimInstance::TryGetMuzzleTransformHandRSpace() const
{
    return GetBBBMainAnimInstanceThreadSafe()->SourceMuzzleTransformHandRSpace;
}

FVector UBBBAnimInstance::GetLeftHandIKPosition() const
{
    const UBBBEquipmentAnimInstance *Weapon = TryGetWeaponAnimInstance();
    if (Weapon)
    {
        return Weapon->GetLeftHandTargetHandRSpace();
    }

    return FVector::ZeroVector;
}

FRotator UBBBAnimInstance::GetLeftHandIKRotation() const
{
    const UBBBEquipmentAnimInstance *Weapon = TryGetWeaponAnimInstance();
    if (Weapon)
    {
        return Weapon->GetLeftHandTargetHandRSpaceRotation();
    }

    return FRotator::ZeroRotator;
}

bool UBBBAnimInstance::HasLeftHandIKTarget() const
{
    const UBBBEquipmentAnimInstance *Weapon = TryGetWeaponAnimInstance();
    return HasMuzzle() && Weapon && Weapon->HasLeftHandTarget();
}

void UBBBAnimInstance::BindWeaponAnimInstance(UBBBEquipmentAnimInstance *InWeaponAnimInstance)
{
    UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    Main->FirePoseRemaining = 0.0f;
    Main->WeaponAnimInstance = InWeaponAnimInstance;
    // 同类武器切换也会换握点 利用主图的惯性混合延续上一帧双臂姿势
    const USkeletalMeshComponent *Mesh = Main->GetSkelMeshComponent();
    const USkeletalMesh *Asset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
    if (Asset && Asset->GetSkeleton())
    {
        Main->RequestSlotGroupInertialization(Asset->GetSkeleton()->GetSlotGroupName(BBBCharacterMontageSlots::UpperBody), 0.24f);
    }
}
