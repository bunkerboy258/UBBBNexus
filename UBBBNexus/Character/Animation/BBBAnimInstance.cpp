#include "BBBWork/UBBBNexus/Character/Animation/BBBAnimInstance.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterRecoilState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/DomainData/States/BBBCharacterWeaponHandlingState.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimInstance.h"
#include "Animation/AimOffsetBlendSpace.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/Skeleton.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBLocomotionAnimSet.h"

namespace
{
using EPhase = EBBBMotionPhase;
using EEight = EBBBLocomotionDirection8;
const FName BallAxes[] = {TEXT("BallLX"), TEXT("BallLY"), TEXT("BallLZ"), TEXT("BallRX"), TEXT("BallRY"), TEXT("BallRZ")};
const FName FootSpeed[] = {TEXT("FootSpeed_L"), TEXT("FootSpeed_R")};
const FName PhaseX(TEXT("FootPhaseX"));
const FName PhaseY(TEXT("FootPhaseY"));
const FName BrakeWindow(TEXT("BrakeWindow"));
const FName Distance(TEXT("Distance"));
const FName TurnYaw(TEXT("TurnYaw"));
const FName TurnGate(TEXT("TurnGate"));

float Length(const FBBBMotionFrame &Frame)
{
    return Frame.Clip ? Frame.Clip->GetPlayLength() : 0.0f;
}

/** 一次写入片段和入口时刻 以免从第零帧误取另一只脚 */
void Enter(FBBBMotionFrame &Frame, EPhase Phase, UAnimSequence *Clip, float Entry = 0.0f)
{
    Frame.Phase = Phase;
    Frame.Clip = Clip;
    Frame.Time = FMath::Clamp(Entry, 0.0f, Length(Frame));
    Frame.EntryTime = Frame.Time;
    Frame.Rate = 1.0f;
    Frame.TurnEnd = 0.0f;
    Frame.TurnAmount = 0.0f;
    Frame.TurnDelta = 0.0f;
}

/** 只在换片时读一次已经混合的足部信息 */
struct FFeet
{
    float Position[6];
    float Speed[2];
    FVector2f Phase;
    bool bValid;

    explicit FFeet(const UAnimInstance &Instance)
    {
        for (int32 Index = 0; Index < 6; ++Index)
        {
            Position[Index] = Instance.GetCurveValue(BallAxes[Index]);
        }
        bValid = Position[2] < -15.0f && Position[5] < -15.0f;
        Speed[0] = Instance.GetCurveValue(FootSpeed[0]);
        Speed[1] = Instance.GetCurveValue(FootSpeed[1]);
        Phase = FVector2f(Instance.GetCurveValue(PhaseX), Instance.GetCurveValue(PhaseY));
    }

    float Error(const UAnimSequence &Clip, float Time) const
    {
        if (!bValid)
        {
            return 0.0f;
        }

        // 混合步相用单位圆表示 支撑脚和离地脚的误差不能等价
        const FVector2f Other(Clip.EvaluateCurveData(PhaseX, Time), Clip.EvaluateCurveData(PhaseY, Time));
        float Score = 110.0f * (Phase - Other).SizeSquared();
        for (int32 Foot = 0; Foot < 2; ++Foot)
        {
            const float Next = Clip.EvaluateCurveData(FootSpeed[Foot], Time);
            const float Plant = FMath::Clamp(1.0f - Speed[Foot] / 105.0f, 0.0f, 1.0f);
            const float OtherPlant = FMath::Clamp(1.0f - Next / 105.0f, 0.0f, 1.0f);
            Score += 450.0f * FMath::Square(Plant - OtherPlant)
                + 0.002f * FMath::Square(FMath::Clamp(Speed[Foot] - Next, -300.0f, 300.0f));
            for (int32 Axis = Foot * 3; Axis < Foot * 3 + 3; ++Axis)
            {
                const float Delta = Clip.EvaluateCurveData(BallAxes[Axis], Time) - Position[Axis];
                Score += (0.45f + Plant) * FMath::Square(Delta);
            }
        }
        return Score;
    }
};

struct FStepEntry
{
    UAnimSequence *Clip = nullptr;
    float Time = 0.0f;
    float Error = MAX_flt;
};

/** 调整入口后再评分 制动距离只在脚位近似时起作用 */
FStepEntry Match(const FFeet &Feet, UAnimSequence *First, UAnimSequence *Second,
    EPhase Phase, float StopDistance = 0.0f)
{
    FStepEntry Best;
    for (UAnimSequence *Clip : {First, Second})
    {
        if (!Clip)
        {
            continue;
        }

        const float Duration = Clip->GetPlayLength();
        const float End = Phase == EPhase::Start ? FMath::Min(Duration, 0.10f)
            : Phase == EPhase::TurnInPlace ? FMath::Min(Duration, 0.17f) : Duration;
        const int32 Count = FMath::Max(1, FMath::CeilToInt(End * 30.0f));
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const float Time = End * Index / Count;
            float Penalty = 0.0f;
            if (Phase == EPhase::Stop)
            {
                if (!Feet.bValid || Clip->EvaluateCurveData(BrakeWindow, Time) < 0.75f)
                {
                    continue;
                }
                const float Remaining = FMath::Abs(Clip->EvaluateCurveData(Distance, Time));
                Penalty = 0.09f * FMath::Square(Remaining - StopDistance);
            }
            if (Phase == EPhase::Start || Phase == EPhase::TurnInPlace)
            {
                Penalty = 12000.0f * FMath::Square(Time);
            }
            const float Score = Feet.Error(*Clip, Time) + Penalty;
            if (Score < Best.Error)
            {
                Best = {Clip, Time, Score};
            }
        }
    }
    return Best;
}

const FBBBStrideDirection *FindStart(const FBBBStrideSet &Set, float Angle)
{
    const FBBBStrideDirection *Best = nullptr;
    float Error = MAX_flt;
    for (const auto &Step : Set.Directions)
    {
        if (!Step.Start)
        {
            continue;
        }
        const float Cost = FMath::Abs(FMath::FindDeltaAngleDegrees(Angle,
            UBBBLocomotionAnimSet::GetAuthoredAngle8(Step.Direction)));
        if (Cost < Error)
        {
            Best = &Step;
            Error = Cost;
        }
    }
    return Best;
}

/** 斜向同时比较相邻两个方向 慢跑还可接同一枪姿的短收步 */
FStepEntry ChooseStop(const UBBBLocomotionAnimSet &Set, const FBBBGroundMotion &Ground,
    const FBBBMotionFrame &Frame, const FFeet &Feet)
{
    FStepEntry Best;
    if (!Feet.bValid)
    {
        return Best;
    }

    const auto Compare = [&](const FBBBStrideSet &Strides, float Bias)
    {
        for (const auto &Step : Strides.Directions)
        {
            const float Angle = UBBBLocomotionAnimSet::GetAuthoredAngle8(Step.Direction);
            const float Offset = FMath::Abs(FMath::FindDeltaAngleDegrees(Frame.LastAngle, Angle));
            if (!Step.Stop || Offset > 57.0f)
            {
                continue;
            }

            auto Entry = Match(Feet, Step.Stop, Step.SecondStop, EPhase::Stop, Ground.StopDistance);
            if (Entry.Clip && Entry.Error + Bias < Best.Error)
            {
                Entry.Error += Bias;
                Best = Entry;
            }
        }
    };

    const bool bRun = Ground.bReleasedRun && !Frame.bLow;
    Compare(Set.Strides(Frame.bLow, bRun, Frame.bReady), 0.0f);
    if (bRun)
    {
        Compare(Set.Strides(false, false, Frame.bReady), 80.0f);
    }
    return Best;
}

const FBBBTurnStep *PickTurn(const TArray<FBBBTurnStep> &Turns, float Yaw, bool bSweep)
{
    const FBBBTurnStep *Best = nullptr;
    float Error = MAX_flt;
    for (const auto &Step : Turns)
    {
        if (!Step.Clip || Step.Angle * Yaw <= 0.0f)
        {
            continue;
        }
        const float Score = FMath::Abs(Yaw - Step.Angle) + (Step.bContinuous == bSweep ? 0.0f : 200.0f);
        if (Score < Error)
        {
            Best = &Step;
            Error = Score;
        }
    }
    return Best;
}

void BeginTurn(FBBBMotionFrame &Frame, EPhase Phase, const FBBBTurnStep &Step, float Demand, const FFeet &Feet)
{
    // 从上次换脚的结果接入 只把入口之后的角度计入本次转动
    const auto Entry = Match(Feet, Step.Clip, nullptr, Phase);
    Enter(Frame, Phase, Step.Clip, Entry.Time);
    const float Consumed = Step.Clip->EvaluateCurveData(TurnYaw, Entry.Time);
    const float Remaining = Step.Angle - Consumed;
    Frame.TurnScale = Step.bContinuous || FMath::Abs(Remaining) < 1.0f
        ? 1.0f : FMath::Clamp(Demand / Remaining, 0.73f, 1.25f);
    Frame.TurnDelta = Consumed * Frame.TurnScale;
    Frame.TurnEnd = Step.SettleTime > 0.0f ? FMath::Min(Step.SettleTime, Length(Frame)) : Length(Frame);
    Frame.TurnAmount = Step.Angle;
    Frame.WaitSeconds = 0.0f;
}

/** 离地时只在兼容步态和枪姿内比较脚位 */
int32 PickJump(const UBBBLocomotionAnimSet &Set, const FBBBMotionFrame &Frame, const FFeet &Feet)
{
    const bool bStationary = Frame.PreviousSpeed < 32.0f;
    int32 Index = INDEX_NONE;
    float Best = MAX_flt;
    for (int32 Id = 0; Id < Set.Jumps.Num(); ++Id)
    {
        const auto &Jump = Set.Jumps[Id];
        if (!Jump.Takeoff || !Jump.Air || !Jump.Landing)
        {
            continue;
        }
        const float Angle = UBBBLocomotionAnimSet::GetAuthoredAngle4(Jump.Direction);
        const float DirectionError = bStationary ? 0.0f : FMath::Abs(FMath::FindDeltaAngleDegrees(Frame.LastAngle, Angle));
        const float Cost = (Jump.bStationary != bStationary ? 1.e7f : 0.0f)
            + (Jump.bShouldered != Frame.bReady ? 1.e6f : 0.0f)
            + DirectionError * 240.0f + (!bStationary && Jump.bRunning != Frame.bJog ? 3200.0f : 0.0f)
            + FMath::Min(Feet.Error(*Jump.Takeoff, 0.0f), 3000.0f);
        if (Cost < Best)
        {
            Index = Id;
            Best = Cost;
        }
    }
    return Index;
}

/** 两个跳跃按蹬地和承重事件对应 保持原始下肢和脚步曲线 */
void SampleAirGrip(FBBBMotionFrame &Frame, const UBBBLocomotionAnimSet &Set, bool bShouldered, float DeltaTime)
{
    Frame.AirUpper = Frame.Clip;
    Frame.AirUpperTime = Frame.Time;
    static const FName Grip(TEXT("CarryGrip"));
    Frame.AirCarry = Frame.Clip ? Frame.Clip->EvaluateCurveData(Grip, Frame.Time) : 0.0f;
    if (!Set.Jumps.IsValidIndex(Frame.PairedJump))
    {
        Frame.AirUpperWeight = 0.0f;
        return;
    }

    const auto &Base = Set.Jumps[Frame.JumpIndex];
    const auto &Other = Set.Jumps[Frame.PairedJump];
    const bool bSwap = Other.bShouldered == bShouldered;
    Frame.AirUpperWeight = FMath::FInterpConstantTo(Frame.AirUpperWeight, bSwap ? 1.0f : 0.0f, DeltaTime, 6.0f);
    if (Frame.AirUpperWeight <= 0.0f)
    {
        return;
    }

    const bool bLanding = Frame.Phase == EPhase::Land;
    Frame.AirUpper = bLanding ? Other.Landing : Frame.Phase == EPhase::JumpStart ? Other.Takeoff : Other.Air;
    float From = 0.0f;
    float To = 0.0f;
    float End = Length(Frame);
    float TargetEnd = Frame.AirUpper->GetPlayLength();
    if (bLanding)
    {
        if (Frame.Time < Base.TouchTime)
        {
            End = Base.TouchTime;
            TargetEnd = Other.TouchTime;
        }
        else if (Frame.Time < Base.LoadTime)
        {
            From = Base.TouchTime;
            To = Other.TouchTime;
            End = Base.LoadTime;
            TargetEnd = Other.LoadTime;
        }
        else
        {
            From = Base.LoadTime;
            To = Other.LoadTime;
        }
    }
    const float Alpha = FMath::Clamp((Frame.Time - From) / FMath::Max(End - From, UE_SMALL_NUMBER), 0.0f, 1.0f);
    Frame.AirUpperTime = FMath::Lerp(To, TargetEnd, Alpha);
    Frame.AirCarry = FMath::Lerp(Frame.AirCarry,
        Frame.AirUpper->EvaluateCurveData(Grip, Frame.AirUpperTime), Frame.AirUpperWeight);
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

FVector UBBBAnimInstance::GetStrideDirection() const
{
    return SourceMeshWorldTransform.InverseTransformVectorNoScale(SourceVelocity.GetSafeNormal2D()).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
}

FName UBBBAnimInstance::GetCurrentGroundedStateName() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    const int32 Index = Main ? Main->GetStateMachineIndex(TEXT("Grounded")) : INDEX_NONE;
    return Index != INDEX_NONE ? Main->GetCurrentStateName(Index) : NAME_None;
}

bool UBBBAnimInstance::IsWeaponReady() const
{
    const UBBBAnimInstance *Main = GetBBBMainAnimInstanceThreadSafe();
    return Main->bSourceHasMuzzle && Main->Ground.bShouldered
        && !Main->Ground.bOverrideBody && !Main->Ground.bHandling && Main->IsFacingWithinAimCone(75.0f);
}

UAimOffsetBlendSpace *UBBBAnimInstance::GetWeaponOffsetGrid() const
{
    const auto *Main = GetBBBMainAnimInstanceThreadSafe();
    const auto *Set = Main->SourceLocomotionAnimSet.Get();
    if (!Set || !Main->bWeaponAnimationBound)
    {
        return nullptr;
    }
    if (Main->bSourceCrouching)
    {
        return Set->RecoilCrouch;
    }
    return Main->bSourceAiming ? Set->RecoilAim.Get() : Set->RecoilHip.Get();
}

FRotator UBBBAnimInstance::GetCarryRotation() const
{
    const auto *Main = GetBBBMainAnimInstanceThreadSafe();
    static const FName Carry(TEXT("CarryGrip"));
    const float Alpha = FMath::Clamp(Main->GetCurveValue(Carry), 0.0f, 1.0f);
    return FQuat::Slerp(FQuat::Identity, Main->SourceRightHandGripRotationOffset.Quaternion(), Alpha).Rotator();
}

FBBBMotionFrame UBBBAnimInstance::SampleMotion(const FBBBMotionFrame &Previous, float DeltaTime) const
{
    const UBBBLocomotionAnimSet *Set = SourceLocomotionAnimSet.Get();
    if (!Set)
    {
        return {};
    }

    const float Delta = FMath::Clamp(DeltaTime, 0.0f, 0.2f);
    const bool bReset = Ground.bReset || !Previous.bInitialized || Previous.bBlocked || Ground.bOverrideBody;
    FBBBMotionFrame Frame = bReset ? FBBBMotionFrame{} : Previous;
    if (bReset)
    {
        Frame.bLow = bSourceCrouching;
        Frame.bReady = Ground.bShouldered;
        Frame.bJog = IsRunning();
        Frame.Heading = SourceFacingWorld.Yaw;
        Frame.FootYaw = Ground.MeshHeading;
        Frame.Course = SourceVelocity.Rotation().Yaw;
        Frame.PreviousSpeed = Ground.Speed;
        Frame.LastAngle = Ground.VelocityAngle;
        Frame.AimWeight = IsWeaponReady() ? 1.0f : 0.0f;
        Enter(Frame, EPhase::Idle, Set->Posture(Frame.bLow, Frame.bReady).Idle);
    }
    Frame.bBlocked = Ground.bOverrideBody;
    if (!Frame.bBlocked)
    {
        Frame.Time += Frame.Rate * Delta;
        SampleHeading(Frame, Delta);
        SampleAir(Frame, Delta);
        if (Frame.bAir)
        {
            SampleAirGrip(Frame, *Set, Ground.bShouldered, Delta);
        }
        else
        {
            Frame.AirUpper = nullptr;
            Frame.AirUpperWeight = 0.0f;
            SampleGround(Frame, Delta);
        }
        SampleControls(Frame, Delta);
    }
    Frame.bGround = !Frame.bAir;
    Frame.bInitialized = true;
    if (bSourceMovingOnGround)
    {
        Frame.LastAngle = Ground.VelocityAngle;
        Frame.PreviousSpeed = Ground.Speed;
    }
    return Frame;
}

void UBBBAnimInstance::SampleHeading(FBBBMotionFrame &Frame, const float DeltaTime) const
{
    // 目标角逐帧解包 平台自转只更新基准 网格平滑不产生新的转向意图
    const float BaseYaw = Frame.bInitialized ? Ground.BaseYawDelta : 0.0f;
    const float Heading = SourceEquipmentType == EBBBEquipmentType::None ? SourceActorRotation.Yaw : SourceFacingWorld.Yaw;
    float Change = FMath::FindDeltaAngleDegrees(Frame.Heading + BaseYaw, Heading);
    if (FMath::Abs(Change) > 179.95f && FMath::Abs(Frame.YawRate) > 1.0f)
    {
        Change = FMath::Sign(Frame.YawRate) * FMath::Abs(Change);
    }
    Frame.Heading = Heading;
    Frame.FootYaw = FRotator::NormalizeAxis(Frame.FootYaw + BaseYaw);
    const float Rate = DeltaTime > UE_SMALL_NUMBER ? Change / DeltaTime : 0.0f;
    Frame.SweepSeconds = FMath::Abs(Rate) > 12.0f
        ? (Rate * Frame.YawRate > 0.0f ? Frame.SweepSeconds : 0.0f) + DeltaTime : 0.0f;
    Frame.YawRate = FMath::FInterpTo(Frame.YawRate, Rate, DeltaTime, 13.0f);
    Frame.PendingYaw = Frame.bInitialized ? Frame.PendingYaw + Change
        : FMath::FindDeltaAngleDegrees(Frame.FootYaw, Heading);

    if (Frame.TurnEnd > 0.0f && Frame.Clip)
    {
        // 同一时刻只消费新增的转角 中断后已经完成的部分不会再算一次
        const float Sample = FMath::Min(Frame.Time, Length(Frame));
        const float Total = Frame.Clip->EvaluateCurveData(TurnYaw, Sample) * Frame.TurnScale;
        const float Advance = Total - Frame.TurnDelta;
        Frame.FootYaw = FRotator::NormalizeAxis(Frame.FootYaw + Advance);
        Frame.PendingYaw -= Advance;
        Frame.TurnDelta = Total;
    }
    if (FMath::Abs(Frame.PendingYaw) > 360.0f)
    {
        // 过快的连续绕圈不排队补演整圈
        Frame.PendingYaw = FMath::Fmod(Frame.PendingYaw, 360.0f);
    }
    const float Error = FMath::Abs(Frame.PendingYaw);
    const float Threshold = Ground.bShouldered ? 30.0f : 45.0f;
    // 正在收脚时的小幅余角不应再次触发完整迈步
    if (Error <= 15.0f || (Frame.Phase == EPhase::TurnInPlace && Error < Threshold)
        || Ground.bDriven || !bSourceMovingOnGround)
    {
        Frame.WaitSeconds = 0.0f;
    }
    else if (Error >= Threshold || Frame.WaitSeconds > 0.0f)
    {
        Frame.WaitSeconds += DeltaTime;
    }
}

void UBBBAnimInstance::SampleAir(FBBBMotionFrame &Frame, const float DeltaTime) const
{
    const auto &Set = *SourceLocomotionAnimSet;
    const bool bOffGround = SourceMovementMode == MOVE_Falling;
    const bool bPush = Ground.bJumpImpulse && Frame.bInitialized;
    Frame.AirSeconds = bOffGround ? Frame.AirSeconds + DeltaTime : 0.0f;
    if (!Frame.bAir && !bOffGround)
    {
        return;
    }

    if (bPush || !Frame.bAir)
    {
        // 下小台阶时短暂失去接触无需起跳 高处重现直接进入空中
        if (!bPush && Frame.bInitialized && Frame.AirSeconds < 0.075f
            && GroundDistance >= 0.0f && GroundDistance < 42.0f)
        {
            return;
        }

        Frame.bReady = Ground.bShouldered;
        Frame.JumpIndex = PickJump(Set, Frame, FFeet(*this));
        Frame.bAir = Set.Jumps.IsValidIndex(Frame.JumpIndex);
        if (!Frame.bAir)
        {
            return;
        }

        Frame.LandingSpeed = 0.0f;
        Frame.bLeftGround = true;
        const auto &Group = Set.Jumps[Frame.JumpIndex];
        Frame.AirUpperWeight = 0.0f;
        Frame.PairedJump = Set.Jumps.IndexOfByPredicate([&Group](const FBBBJumpPhrase &Other)
        {
            return Other.bShouldered != Group.bShouldered && Other.bStationary == Group.bStationary
                && Other.bRunning == Group.bRunning && Other.Direction == Group.Direction
                && Other.bLeftFootUp == Group.bLeftFootUp && Other.Takeoff && Other.Air && Other.Landing;
        });
        if (bPush)
        {
            Enter(Frame, EPhase::JumpStart, Group.Takeoff);
            const float ApexTime = SourceVelocity.Z / FMath::Max(1.0f, Ground.Gravity);
            Frame.Rate = FMath::Clamp(Length(Frame) / FMath::Max(ApexTime, 0.1f), 0.85f, 1.65f);
        }
        else
        {
            Enter(Frame, EPhase::FallLoop, Group.Air);
        }
    }

    const auto &Jump = Set.Jumps[Frame.JumpIndex];
    const float Down = -SourceVelocity.Z;
    Frame.LandingSpeed = FMath::Max(Frame.LandingSpeed, Ground.ImpactSpeed);
    if (bOffGround)
    {
        if (!Frame.bLeftGround)
        {
            Frame.bLeftGround = true;
            Enter(Frame, EPhase::FallLoop, Jump.Air);
        }
        if (Frame.Phase == EPhase::JumpStart && (Down >= 0.0f || Frame.Time >= Length(Frame)))
        {
            Enter(Frame, EPhase::FallLoop, Jump.Air);
        }

        // 只有可站立地面才预测首触点 不提前认定角色已着地
        const float Remaining = GroundDistance >= 0.0f && Down > 0.0f
            ? 2.0f * GroundDistance / (Down + FMath::Sqrt(Down * Down + 2.0f * Ground.Gravity * GroundDistance))
            : MAX_flt;
        if (Remaining <= Jump.TouchTime)
        {
            if (Frame.Phase != EPhase::Land)
            {
                Enter(Frame, EPhase::Land, Jump.Landing, Jump.TouchTime - Remaining);
            }
            Frame.Time = FMath::Min(Jump.TouchTime, FMath::Max(Frame.Time, Jump.TouchTime - Remaining));
        }
        else if (Frame.Phase == EPhase::Land && Remaining > Jump.TouchTime + 0.055f)
        {
            Enter(Frame, EPhase::FallLoop, Jump.Air);
        }
        if (Frame.Phase == EPhase::FallLoop && Length(Frame) > UE_SMALL_NUMBER)
        {
            Frame.Time = FMath::Fmod(Frame.Time, Length(Frame));
        }
        return;
    }

    if (Frame.Phase != EPhase::Land)
    {
        Enter(Frame, EPhase::Land, Jump.Landing, Jump.TouchTime);
    }
    if (Frame.bLeftGround)
    {
        Frame.Time = Jump.TouchTime;
        Frame.bLeftGround = false;
    }

    const float Floor = FMath::Min(Jump.LoadTime, Length(Frame));
    const float Impact = FMath::GetMappedRangeValueClamped(FVector2f(560.0f, 980.0f), FVector2f(0.0f, 0.72f), Frame.LandingSpeed);
    const float Release = FMath::Lerp(Floor, Length(Frame), Ground.bDriven ? Impact : FMath::Max(Impact, 0.72f));
    if (Frame.Time >= Release)
    {
        Frame.bAir = false;
        Frame.JumpIndex = INDEX_NONE;
    }
}

void UBBBAnimInstance::SampleGround(FBBBMotionFrame &Frame, float DeltaTime) const
{
    const auto &Set = *SourceLocomotionAnimSet;
    const bool bReady = Ground.bShouldered;
    const bool bLow = bSourceCrouching;
    const bool bJog = IsRunning();
    const bool bChanged = Frame.bLow != bLow || Frame.bReady != bReady;
    const auto &Posture = Set.Posture(bLow, bReady);
    const float Demand = Frame.PendingYaw;
    const float AbsYaw = FMath::Abs(Demand);
    Frame.WarpYaw = 0.0f;
    Frame.bWarp = false;
    Frame.StrideScale = 1.0f;
    if (Ground.bDriven)
    {
        const auto &Strides = Set.Strides(bLow, bJog, bReady);
        const bool bNewStep = Frame.Phase != EPhase::Cycle && Frame.Phase != EPhase::Start
            && Frame.Phase != EPhase::Land && Frame.bInitialized;
        const bool bSameGait = !bChanged && Frame.bJog == bJog;
        const bool bKeepStart = Frame.Phase == EPhase::Start && bSameGait
            && Frame.Time < Length(Frame) - 0.025f
            && FMath::Abs(FMath::FindDeltaAngleDegrees(Frame.EntryAngle, Ground.InputAngle)) < 52.0f;
        Frame.RestSeconds = 0.0f;
        Frame.bLow = bLow;
        Frame.bReady = bReady;
        Frame.bJog = bJog;
        if (bNewStep && Ground.DrivenSeconds <= 0.18f && Frame.PreviousSpeed < FMath::Max(50.0f, SourceMaxSpeed * 0.55f))
        {
            // 按输入相对视线选起步 横移不能因胶囊正在追随视角而误入转身向前
            const bool bForward = FMath::Abs(Ground.InputAngle) < 25.0f;
            const auto *Turn = bForward && AbsYaw > 32.0f ? PickTurn(Strides.TurningStarts, Demand, false) : nullptr;
            if (Turn)
            {
                BeginTurn(Frame, EPhase::Start, *Turn, Demand, FFeet(*this));
                Frame.AuthoredAngle = 0.0f;
                Frame.EntryAngle = 0.0f;
                return;
            }
            if (const auto *Step = FindStart(Strides, Ground.InputAngle))
            {
                const auto Entry = Match(FFeet(*this), Step->Start, Step->SecondStart, EPhase::Start);
                if (Entry.Clip)
                {
                    Enter(Frame, EPhase::Start, Entry.Clip, Entry.Time);
                    Frame.EntryAngle = Ground.InputAngle;
                    Frame.AuthoredAngle = Set.GetAuthoredAngle8(Step->Direction);
                    return;
                }
            }
        }
        if (bKeepStart)
        {
            // 保留起步的预备动作 有实质位移后才按胶囊的实走距离微调播放速度
            if (Frame.Time - Frame.EntryTime > 0.12f && Frame.Clip && DeltaTime > UE_SMALL_NUMBER)
            {
                const float End = FMath::Min(Frame.Time + DeltaTime, Length(Frame));
                const float Step = Frame.Clip->EvaluateCurveData(Distance, End)
                    - Frame.Clip->EvaluateCurveData(Distance, Frame.Time);
                const float Target = Step > 20.0f * DeltaTime
                    ? FMath::Clamp(Ground.Travel / Step, 0.88f, 1.22f) : 1.0f;
                Frame.Rate = FMath::FInterpTo(Frame.Rate, Target, DeltaTime, 10.0f);
            }
            Frame.bWarp = Frame.TurnEnd <= 0.0f;
            Frame.WarpYaw = FMath::Clamp(FMath::FindDeltaAngleDegrees(Frame.AuthoredAngle, Ground.InputAngle), -24.0f, 24.0f);
            return;
        }

        const auto *Step = Strides.Find(Ground.Direction);
        if (!ensure(Step && Step->Cycle))
        {
            Enter(Frame, EPhase::Idle, Posture.Idle);
            return;
        }
        const bool bBack = Ground.bBackpedal && Step->Backpedal;
        UAnimSequence *Cycle = bBack ? Step->Backpedal.Get() : Step->Cycle.Get();
        float Speed = bBack ? Step->BackpedalSpeed : Step->Speed;

        // 用实际轨迹的角速度判断弧线 镜头扫动不能把直线走跑切成弧线
        const float Course = SourceVelocity.Rotation().Yaw;
        const float ArcRate = DeltaTime > UE_SMALL_NUMBER
            ? FMath::FindDeltaAngleDegrees(Frame.Course + Ground.BaseYawDelta, Course) / DeltaTime : 0.0f;
        Frame.Course = Course;
        const bool bArc = Ground.Direction == EEight::Forward && Strides.CurveRate > 0.0f
            && FMath::Abs(Ground.Speed - Strides.CurveSpeed) < Strides.CurveSpeed * 0.24f
            && FMath::Abs(FMath::Abs(ArcRate) - Strides.CurveRate) < Strides.CurveRate * 0.40f;
        Frame.CurveSeconds = bArc && ArcRate * Frame.CurveSeconds >= 0.0f
            ? Frame.CurveSeconds + FMath::Sign(ArcRate) * DeltaTime : 0.0f;
        UAnimSequence *Curve = ArcRate < 0.0f ? Strides.CurveLeft.Get() : Strides.CurveRight.Get();
        if (Curve && FMath::Abs(Frame.CurveSeconds) > 0.18f)
        {
            Cycle = Curve;
            Speed = Strides.CurveSpeed;
        }
        if (Frame.Phase != EPhase::Cycle || Frame.Clip != Cycle)
        {
            const bool bAtSeam = Frame.Phase == EPhase::Start && bSameGait && Step->Cycle == Cycle
                && Frame.Time >= Length(Frame) - 0.025f
                && FMath::IsNearlyEqual(Frame.AuthoredAngle, Set.GetAuthoredAngle8(Ground.Direction));
            const float Time = bAtSeam ? 0.0f : Match(FFeet(*this), Cycle, nullptr, EPhase::Cycle).Time;
            Enter(Frame, EPhase::Cycle, Cycle, Time);
        }
        const float Ratio = Ground.Speed / FMath::Max(Speed, 1.0f);
        Frame.Rate = FMath::Clamp(Ratio, 0.84f, 1.16f);
        Frame.StrideScale = FMath::Clamp(Ratio / Frame.Rate, 0.78f, 1.16f);
        Frame.bWarp = true;
        Frame.WarpYaw = FMath::Clamp(FMath::FindDeltaAngleDegrees(Set.GetAuthoredAngle8(Ground.Direction),
            Ground.VelocityAngle), -28.0f, 28.0f);
        Frame.Time = FMath::Fmod(Frame.Time, FMath::Max(Length(Frame), UE_SMALL_NUMBER));
        return;
    }

    Frame.CurveSeconds = 0.0f;
    if (Frame.Phase == EPhase::TurnInPlace)
    {
        const bool bReversed = Demand * Frame.TurnAmount < -15.0f * FMath::Abs(Frame.TurnAmount);
        const bool bCanChange = Frame.Clip && Frame.Clip->EvaluateCurveData(TurnGate, Frame.Time) > 0.7f;
        const bool bRetarget = bReversed || bChanged || (AbsYaw < 15.0f && FMath::Abs(Frame.TurnDelta) < 5.0f)
            || (AbsYaw > 105.0f && FMath::Abs(Frame.TurnAmount) < 80.0f && Frame.Time > 0.18f);
        if (Frame.Time < Frame.TurnEnd && !(bCanChange && bRetarget))
        {
            Frame.Rate = FMath::Clamp(1.0f + (AbsYaw - (bReady ? 48.0f : 78.0f)) / 225.0f, 1.0f, 1.50f);
            return;
        }
    }

    // 连续快速甩镜时允许多采样几帧 待目标停住或接近半圈立即选片
    const bool bFastSweep = Frame.SweepSeconds > 0.0f && FMath::Abs(Frame.YawRate) > 360.0f
        && Demand * Frame.YawRate > 0.0f && AbsYaw < 175.0f;
    const bool bTurning = bSourceMovingOnGround && Ground.Speed < 12.0f
        && (Frame.WaitSeconds > (bFastSweep ? 0.21f : 0.095f) || (AbsYaw >= 80.0f && !bFastSweep));
    if (bTurning)
    {
        const bool bContinuous = Frame.SweepSeconds > 0.14f && Demand * Frame.YawRate > 0.0f
            && FMath::Abs(Frame.YawRate) < 105.0f && AbsYaw < 78.0f;
        if (const auto *Turn = PickTurn(Posture.Turns, Demand, bContinuous))
        {
            BeginTurn(Frame, EPhase::TurnInPlace, *Turn, Demand, FFeet(*this));
            Frame.bReady = bReady;
            Frame.bLow = bLow;
            Frame.RestSeconds = 0.0f;
            return;
        }
    }

    if ((Frame.Phase == EPhase::Cycle || Frame.Phase == EPhase::Start) && !bChanged
        && Ground.DrivenSeconds >= 0.26f && Ground.ReleaseSpeed >= 0.68f * FMath::Max(60.0f, SourceMaxSpeed))
    {
        const FFeet Feet(*this);
        const auto Entry = ChooseStop(Set, Ground, Frame, Feet);
        // 蹲走比跪姿待机高出一截 脚位不理想时再与直接落回待机比较
        const bool bBetterKneel = Entry.Clip && Frame.bLow && Frame.Phase == EPhase::Cycle
            && Entry.Error >= 2150.0f && Posture.Idle && Entry.Error < Feet.Error(*Posture.Idle, 0.0f);
        if (Entry.Clip && (Entry.Error < 2150.0f || bBetterKneel))
        {
            Enter(Frame, EPhase::Stop, Entry.Clip, Entry.Time);
            return;
        }
    }

    // 曲线正值表示可接入 负值表示收脚完成 不继续播放尾部重复的静止帧
    const bool bBraking = Frame.Phase == EPhase::Stop && Frame.Clip
        && Frame.Clip->EvaluateCurveData(BrakeWindow, Frame.Time) > -0.5f;
    if (!bChanged && (bBraking || (Frame.Phase == EPhase::Stance && !Ground.bHandling))
        && Frame.Time < Length(Frame) - 0.055f)
    {
        return;
    }
    const bool bSingleChange = (Frame.bLow != bLow) != (Frame.bReady != bReady);
    if (bSingleChange && !Ground.bHandling && (Frame.Phase == EPhase::Idle || Frame.Phase == EPhase::Stance) && Ground.Speed < 10.0f)
    {
        const auto &From = Set.Posture(Frame.bLow, Frame.bReady);
        UAnimSequence *Change = Frame.bLow != bLow ? From.ChangeHeight.Get() : From.ChangeGrip.Get();
        if (Change)
        {
            float Entry = 0.0f;
            if (Frame.bLow != bLow)
            {
                Frame.bLow = bLow;
            }
            else
            {
                // 在抬枪与放枪之间反向时 从已经过渡到的枪姿接回 避免短按被整段放枪挡住
                if (Frame.Phase == EPhase::Stance && Frame.Clip == Posture.ChangeGrip)
                {
                    static const FName Grip(TEXT("CarryGrip"));
                    const float Current = GetCurveValue(Grip);
                    float Best = MAX_flt;
                    for (float Time = 0.0f; Time < Change->GetPlayLength(); Time += 1.0f / 30.0f)
                    {
                        const float Cost = FMath::Abs(Current - Change->EvaluateCurveData(Grip, Time));
                        if (Cost < Best)
                        {
                            Entry = Time;
                            Best = Cost;
                        }
                    }
                }
                Frame.bReady = bReady;
            }
            Frame.RestSeconds = 0.0f;
            Enter(Frame, EPhase::Stance, Change, Entry);
            return;
        }
    }

    const bool bQuiet = !Ground.bHandling && !bSourceAiming && !bSourceFire && AbsYaw < 22.0f;
    if (Frame.Phase != EPhase::Idle || bChanged || (!bQuiet && Frame.Clip != Posture.Idle))
    {
        Frame.RestSeconds = 0.0f;
        Enter(Frame, EPhase::Idle, Posture.Idle);
    }
    Frame.bReady = bReady;
    Frame.bLow = bLow;
    Frame.bJog = false;
    Frame.RestSeconds = bQuiet ? Frame.RestSeconds + DeltaTime : 0.0f;
    if (Frame.Time >= Length(Frame))
    {
        UAnimSequence *Idle = Posture.Idle;
        if (Frame.RestSeconds >= 13.0f && !Posture.Fidgets.IsEmpty())
        {
            Idle = Posture.Fidgets[Frame.IdleIndex++ % Posture.Fidgets.Num()];
            Frame.RestSeconds = 0.0f;
        }
        else if (bQuiet && Frame.Clip == Posture.Idle && Posture.Alternate)
        {
            Idle = Posture.Alternate;
        }
        Enter(Frame, EPhase::Idle, Idle);
    }
}

void UBBBAnimInstance::SampleControls(FBBBMotionFrame &Frame, float DeltaTime) const
{
    const auto &Pose = SourceLocomotionAnimSet->Posture(bSourceCrouching, Ground.bShouldered);
    const bool bFootTurn = Frame.Phase == EPhase::TurnInPlace || (Frame.Phase == EPhase::Start && Frame.TurnEnd > 0.0f);
    if (!bFootTurn && (Ground.bDriven || Frame.bAir || Pose.Turns.IsEmpty()))
    {
        // 离地与移动释放站姿锚点 只把未完成的角度带进新状态
        const float Delta = FMath::FindDeltaAngleDegrees(Frame.FootYaw, Ground.MeshHeading);
        const float Follow = Frame.bAir ? 9.0f : 17.0f;
        Frame.FootYaw = FRotator::NormalizeAxis(Frame.FootYaw + Delta * (1.0f - FMath::Exp(-Follow * DeltaTime)));
        Frame.PendingYaw = FMath::FindDeltaAngleDegrees(Frame.FootYaw, Frame.Heading);
    }

    Frame.RootYaw = FMath::FindDeltaAngleDegrees(Ground.MeshHeading, Frame.FootYaw);
    const bool bGrounded = bSourceMovingOnGround && !Frame.bLeftGround;
    Frame.FootAlpha = bGrounded ? FMath::FInterpTo(Frame.FootAlpha, 1.0f, DeltaTime, 18.0f) : 0.0f;
    const bool bWhole = Ground.bHandling && bGrounded && !Ground.bDriven && Ground.Speed < 9.0f
        && Frame.Phase == EPhase::Idle;
    Frame.BodyWeight = FMath::FInterpConstantTo(Frame.BodyWeight, bWhole ? 1.0f : 0.0f, DeltaTime, 7.5f);

    const float Limit = Ground.bDriven ? 48.0f : 78.0f;
    Frame.View = Pose.View;
    Frame.ViewYaw = FMath::Clamp(Frame.PendingYaw, -Limit, Limit);
    Frame.ViewPitch = FMath::Clamp(FRotator::NormalizeAxis(float(SourceFacingWorld.Pitch)), -90.0f, 90.0f);
    const bool bLook = Pose.View && !Ground.bHandling;
    Frame.ViewAlpha = FMath::FInterpTo(Frame.ViewAlpha, bLook ? 1.0f : 0.0f, DeltaTime, 14.0f);
    const bool bAiming = IsWeaponReady() && FMath::Abs(Frame.PendingYaw) < 86.0f;
    const float Grip = Frame.bAir ? Frame.AirCarry : GetCurveValue(TEXT("CarryGrip"));
    const float Aim = bAiming ? 1.0f - FMath::Clamp(Grip, 0.0f, 1.0f) : 0.0f;
    Frame.AimWeight = FMath::FInterpTo(Frame.AimWeight, Aim, DeltaTime, 24.0f);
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
    UAnimMontage *Montage,
    float Entry)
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
    if (bContainsSlot && Montage_Play(Montage, 1.0f, EMontagePlayReturnType::MontageLength, Entry, false) > 0.0f)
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
    Main->WeaponAnimInstance = InWeaponAnimInstance;
    // 同类武器切换也会换握点 利用主图的惯性混合延续上一帧双臂姿势
    const USkeletalMeshComponent *Mesh = Main->GetSkelMeshComponent();
    const USkeletalMesh *Asset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
    if (Asset && Asset->GetSkeleton())
    {
        Main->RequestSlotGroupInertialization(Asset->GetSkeleton()->GetSlotGroupName(BBBCharacterMontageSlots::UpperBody), 0.24f);
    }
}
