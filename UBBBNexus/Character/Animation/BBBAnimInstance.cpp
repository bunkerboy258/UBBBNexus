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

/** 仅在状态进入时反查单调距离曲线 目标超出素材时取边界姿势 */
float EntryTime(const UAnimSequence &Clip, float Remaining)
{
    float Low = 0.0f;
    float High = Clip.GetPlayLength();
    for (int32 Step = 0; Step < 12; ++Step)
    {
        const float Mid = (Low + High) * 0.5f;
        if (Clip.EvaluateCurveData(DistanceCurve, Mid) < -Remaining)
        {
            Low = Mid;
        }
        else
        {
            High = Mid;
        }
    }
    return Low;
}

/** 读取上一帧混合后的脚位 优先保持支撑脚 再比较摆动脚 */
UAnimSequence *MatchFeet(const UBBBAnimInstance &Instance, UAnimSequence *First, UAnimSequence *Second,
    float Remaining, float &Time)
{
    static const FName Position[] = {TEXT("BallLX"), TEXT("BallLY"), TEXT("BallLZ"), TEXT("BallRX"), TEXT("BallRY"), TEXT("BallRZ")};
    static const FName Speed[] = {TEXT("FootSpeed_L"), TEXT("FootSpeed_R")};
    Time = 0.0f;
    float Current[6];
    for (int32 Axis = 0; Axis < 6; ++Axis)
    {
        Current[Axis] = Instance.GetCurveValue(Position[Axis]);
    }
    const bool bHasPose = Current[2] < -15.0f && Current[5] < -15.0f;
    const float Left = Instance.GetCurveValue(Speed[0]);
    const float Right = Instance.GetCurveValue(Speed[1]);
    const float Support[] = {FMath::Clamp(1.0f - Left / 120.0f, 0.0f, 1.0f),
        FMath::Clamp(1.0f - Right / 120.0f, 0.0f, 1.0f)};
    float Best = MAX_flt;
    UAnimSequence *Selected = nullptr;
    const bool bStart = Remaining < 0.0f;
    for (auto *Clip : {First, Second})
    {
        if (!Clip)
        {
            continue;
        }
        const float Entry = bStart ? 0.0f : EntryTime(*Clip, Remaining);
        // 两段收步末尾可能共用同一支撑脚 只在进入时向前查找半步
        const int32 Samples = bStart || !bHasPose ? 0 : 8;
        for (int32 Frame = 0; Frame <= Samples; ++Frame)
        {
            const float Candidate = Entry - Frame * 0.03f;
            if (Candidate < 0.0f)
            {
                break;
            }
            const float Sample = bStart ? FMath::Min(0.12f, Clip->GetPlayLength()) : Candidate;
            // 把制动距离偏差与脚掌位置误差统一为厘米
            const float Extra = bStart ? 0.0f : FMath::Abs(Clip->EvaluateCurveData(DistanceCurve, Sample) + Remaining);
            float Error = FMath::Square(Frame * 2.0f) + FMath::Square(Extra * 0.5f);
            for (int32 Foot = 0; Foot < 2 && bHasPose; ++Foot)
            {
                const float Plant = FMath::Clamp(1.0f - Clip->EvaluateCurveData(Speed[Foot], Sample) / 120.0f, 0.0f, 1.0f);
                Error += FMath::Square(30.0f * (Plant - Support[Foot]));
                for (int32 Axis = 3 * Foot; Axis < 3 * Foot + 3; ++Axis)
                {
                    const float Delta = Clip->EvaluateCurveData(Position[Axis], Sample) - Current[Axis];
                    Error += (0.5f + Support[Foot]) * FMath::Square(Delta);
                }
            }
            if (Error < Best)
            {
                Selected = Clip;
                Best = Error;
                Time = Candidate;
            }
        }
    }
    return Selected;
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
        : IsRunning() ? (bAim && Set->JogAimStarts.Forward ? Set->JogAimStarts : Set->JogStarts)
        : bAim && Set->AimWalkStarts.Forward ? Set->AimWalkStarts : Set->WalkStarts;
    const auto &Other = bSourceCrouching ? Set->CrouchStartsRight : IsRunning() ? Set->JogStartsRight : Set->WalkStartsRight;
    const bool bAimClip = &Clips == &Set->CrouchAimStarts || &Clips == &Set->JogAimStarts || &Clips == &Set->AimWalkStarts;
    auto *First = PickDirection(Clips, Ground.InputAngle);
    if (bAimClip || !Other.Forward)
    {
        return First;
    }
    float Time;
    return MatchFeet(*this, First, PickDirection(Other, Ground.InputAngle), -1.0f, Time);
}

UAnimSequence *UBBBAnimInstance::SelectCycleSequence() const
{
    const auto *Main = GetBBBMainAnimInstanceThreadSafe();
    const auto *Set = Main->SourceLocomotionAnimSet.Get();
    if (!Set)
    {
        return nullptr;
    }
    return Set->SelectCycle(Main->Ground.Direction, Main->bSourceCrouching, IsRunning(), IsCombatAimPose());
}

float UBBBAnimInstance::GetCycleReferenceSpeed() const
{
    return UBBBLocomotionAnimSet::GetCycleSpeed(SelectCycleSequence());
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
    return bSourceMovingOnGround && !Ground.bReset && SourceLifePhase == EBBBCharacterLifePhase::Alive
        && SourcePhysicalPhase == EBBBCharacterPhysicalPhase::Animated ? 1.0f : 0.0f;
}

bool UBBBAnimInstance::ShouldUseOrientationWarping() const
{
    return (Ground.bDriven || Ground.Speed > 5.0f) && bSourceMovingOnGround;
}

bool UBBBAnimInstance::GroundToStart() const
{
    return Ground.bDriven && Ground.Speed < FMath::Max(85.0f, SourceMaxSpeed * 0.38f) && Ground.DrivenSeconds < 0.15f;
}

bool UBBBAnimInstance::GroundToCycle() const
{
    if (!Ground.bDriven)
    {
        return false;
    }
    const int32 Index = GetStateMachineIndex(TEXT("Grounded"));
    const FName State = Index != INDEX_NONE ? GetCurrentStateName(Index) : NAME_None;
    if (State == TEXT("Start"))
    {
        const auto *Machine = GetStateMachineInstance(Index);
        const float Elapsed = Machine ? Machine->GetCurrentStateElapsedTime() : 0.0f;
        return Ground.bReset || IsNestedStateSequenceNearlyDone(TEXT("Grounded"), State, 0.085f)
            || (Elapsed >= 0.24f && Ground.Speed >= SourceMaxSpeed * 0.94f)
            || Elapsed > 0.42f;
    }
    return !GroundToStart();
}

bool UBBBAnimInstance::GroundToStop() const
{
    return !Ground.bDriven && NeedsBrakeStep(Ground, SourceMaxSpeed);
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
        // 已经进入放松收步后才举枪时衔接换步
        return Previous && IsCombatAimPose() && !bSourceCrouching
            && (Previous == PickDirection(Set->JogStops, Ground.VelocityAngle)
                || Previous == PickDirection(Set->JogStopsRightUp, Ground.VelocityAngle)
                || Previous == PickDirection(Set->WalkStops, Ground.VelocityAngle)
                || Previous == PickDirection(Set->WalkStopsRightUp, Ground.VelocityAngle));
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
    const bool bRecovering = SourceItemType == EBBBItemType::Misc && Ground.bReleasedRun;
    const bool bSettled = !bRecovering && GetCurveValue(DistanceCurve) >= 0.0f
        && GetCurveValue(TEXT("FootSpeed_L")) < 55.0f && GetCurveValue(TEXT("FootSpeed_R")) < 55.0f;
    return (bSettled && Index != INDEX_NONE && GetCurrentStateName(Index) == TEXT("Stop"))
        || IsNestedStateSequenceNearlyDone(TEXT("Grounded"), TEXT("Stop"), 0.075f);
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
    return Main->bSourceHasMuzzle
        && (Main->bSourceAiming || Main->bSourceFire || Main->FirePoseRemaining > 0.0f) && Main->IsFacingWithinAimCone(65.0f);
}

bool UBBBAnimInstance::IsCombatAimPose() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    return Main->bSourceAiming
        || (Main->bSourceHasMuzzle && (Main->bSourceFire || Main->FirePoseRemaining > 0.0f));
}

UAnimSequence *UBBBAnimInstance::SelectStopSequence() const
{
    float Time;
    return MatchStop(Time);
}

UAnimSequence *UBBBAnimInstance::MatchStop(float &Time) const
{
    const auto *Set = SourceLocomotionAnimSet.Get();
    if (!Set)
    {
        return nullptr;
    }
    const bool bAim = IsCombatAimPose();
    const float Remaining = FMath::Max(Ground.StopDistance + Ground.Travel, Ground.ReleaseSpeed * 0.095f);
    const auto Choose = [&](const FBBBLocomotionDirectional8 &Left, const FBBBLocomotionDirectional8 &Right)
    {
        return MatchFeet(*this, PickDirection(Left, Ground.VelocityAngle), PickDirection(Right, Ground.VelocityAngle),
            Remaining, Time);
    };
    if (bSourceCrouching)
    {
        return bAim && Set->CrouchAimStops.Forward ? Choose(Set->CrouchAimStops, Set->CrouchAimStopsRightUp)
            : Choose(Set->CrouchStops, Set->CrouchStopsRightUp);
    }
    if (Ground.bReleasedRun)
    {
        return bAim && Set->JogAimStops.Forward ? Choose(Set->JogAimStops, Set->JogAimStopsRightUp)
            : Choose(Set->JogStops, Set->JogStopsRightUp);
    }
    return bAim && Set->AimWalkStops.Forward ? Choose(Set->AimWalkStops, Set->AimWalkStopsRightUp)
        : Choose(Set->WalkStops, Set->WalkStopsRightUp);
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
    float Time = 0.0f;
    auto *Stop = MatchStop(Time);
    SetGroundSequence(Node, Stop);
    if (Stop)
    {
        USequenceEvaluatorLibrary::SetExplicitTime(AsEvaluator(Node), Time);
    }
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

void UBBBAnimInstance::NativeThreadSafeUpdateAnimation(const float DeltaSeconds)
{
    Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

    if (GetBBBMainAnimInstanceThreadSafe() != this || DeltaSeconds <= UE_KINDA_SMALL_NUMBER)
    {
        return;
    }
    const auto *MotionSet = SourceLocomotionAnimSet.Get();
    const int32 Machine = GetStateMachineIndex(TEXT("Grounded"));
    const FName State = Machine != INDEX_NONE ? GetCurrentStateName(Machine) : NAME_None;
    const bool bCardinal = MotionSet && !MotionSet->WalkStarts.HasDiagonals()
        && (State == TEXT("Start") || State == TEXT("Stop"));
    const float AuthoredYaw = bCardinal ? UBBBLocomotionAnimSet::GetAuthoredAngle4(Ground.Cardinal)
        : UBBBLocomotionAnimSet::GetAuthoredAngle8(Ground.Direction);
    const bool bTurningToIntent = SourceItemType == EBBBItemType::Misc
        && State == TEXT("Start");
    const float TargetWarpAngle = ShouldUseOrientationWarping() && !bTurningToIntent
        ? FMath::Clamp(FMath::FindDeltaAngleDegrees(AuthoredYaw, Ground.VelocityAngle), -45.0f, 45.0f) : 0.0f;
    OrientationWarpingAngle = Ground.bReset ? 0.0f : FMath::FInterpTo(OrientationWarpingAngle, TargetWarpAngle, DeltaSeconds, 15.0f);

    const UBBBLocomotionAnimSet *Set = SourceLocomotionAnimSet.Get();
    const float FacingDeltaYaw = FMath::FindDeltaAngleDegrees(SourceActorRotation.Yaw, SourceFacingWorld.Yaw);
    const float FacingPitch = FMath::Clamp(FMath::UnwindDegrees(SourceFacingWorld.Pitch), -90.0f, 90.0f);
    const bool bCombatAim = IsCombatAimPose();
    const bool bHasAimOffset = Set && ((bSourceCrouching && Set->CrouchAimOffset) || Set->AimOffset);
    const bool bCanAimOffset = bHasAimOffset
        && SourceLifePhase == EBBBCharacterLifePhase::Alive
        && SourcePhysicalPhase == EBBBCharacterPhysicalPhase::Animated
        && bCombatAim;
    AimOffsetAlpha = FMath::FInterpTo(AimOffsetAlpha, bCanAimOffset ? 1.0f : 0.0f, DeltaSeconds, 12.0f);
    AimOffsetYaw = FMath::FInterpTo(AimOffsetYaw, bCanAimOffset ? FMath::Clamp(FacingDeltaYaw, -90.0f, 90.0f) : 0.0f, DeltaSeconds, 14.0f);
    AimOffsetPitch = FMath::FInterpTo(AimOffsetPitch, bCanAimOffset ? FacingPitch : 0.0f, DeltaSeconds, 14.0f);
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
