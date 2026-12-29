#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBLocomotionAnimSet.h"
#include "Animation/AnimSequence.h"

bool FBBBLocomotionDirectional8::HasDiagonals() const
{
    return ForwardLeft && ForwardRight && BackwardLeft && BackwardRight;
}

UAnimSequence *FBBBLocomotionDirectional8::Select(const EBBBLocomotionDirection8 Direction) const
{
    switch (Direction)
    {
    case EBBBLocomotionDirection8::ForwardLeft:
        return ForwardLeft ? ForwardLeft.Get() : (Left ? Left.Get() : Forward.Get());
    case EBBBLocomotionDirection8::ForwardRight:
        return ForwardRight ? ForwardRight.Get() : (Right ? Right.Get() : Forward.Get());
    case EBBBLocomotionDirection8::Left:
        return Left ? Left.Get() : Forward.Get();
    case EBBBLocomotionDirection8::Right:
        return Right ? Right.Get() : Forward.Get();
    case EBBBLocomotionDirection8::BackwardLeft:
        return BackwardLeft ? BackwardLeft.Get() : (Backward ? Backward.Get() : Forward.Get());
    case EBBBLocomotionDirection8::BackwardRight:
        return BackwardRight ? BackwardRight.Get() : (Backward ? Backward.Get() : Forward.Get());
    case EBBBLocomotionDirection8::Backward:
        return Backward ? Backward.Get() : Forward.Get();
    case EBBBLocomotionDirection8::Forward:
    default:
        return Forward.Get();
    }
}

UAnimSequence *UBBBLocomotionAnimSet::SelectCycle(
    const EBBBLocomotionDirection8 Direction, const bool bCrouch, const bool bRun, const bool bAim) const
{
    const auto &Cycles = bCrouch ? (bAim && CrouchAimCycles8.Forward ? CrouchAimCycles8 : CrouchCycles8)
        : bRun ? (bAim && JogAimCycles.Forward ? JogAimCycles : JogCycles)
        : bAim && AimWalkCycles.Forward ? AimWalkCycles : WalkCycles;
    return Cycles.Select(Direction);
}

float UBBBLocomotionAnimSet::GetCycleSpeed(const UAnimSequence *Cycle)
{
    static const FName GroundSpeed(TEXT("GroundSpeed"));
    const float Speed = Cycle ? Cycle->EvaluateCurveData(GroundSpeed, 0.0f) : 0.0f;
    return FMath::IsFinite(Speed) ? FMath::Max(Speed, 1.0f) : 1.0f;
}

float UBBBLocomotionAnimSet::GetAuthoredAngle8(const EBBBLocomotionDirection8 Direction)
{
    switch (Direction)
    {
    case EBBBLocomotionDirection8::ForwardLeft:   return -45.0f;
    case EBBBLocomotionDirection8::ForwardRight:  return 45.0f;
    case EBBBLocomotionDirection8::Left:          return -90.0f;
    case EBBBLocomotionDirection8::Right:         return 90.0f;
    case EBBBLocomotionDirection8::BackwardLeft:  return -135.0f;
    case EBBBLocomotionDirection8::BackwardRight: return 135.0f;
    case EBBBLocomotionDirection8::Backward:      return 180.0f;
    case EBBBLocomotionDirection8::Forward:
    default:                                      return 0.0f;
    }
}

float UBBBLocomotionAnimSet::GetAuthoredAngle4(const EBBBLocomotionDirection4 Direction)
{
    switch (Direction)
    {
    case EBBBLocomotionDirection4::Left:     return -90.0f;
    case EBBBLocomotionDirection4::Right:    return 90.0f;
    case EBBBLocomotionDirection4::Backward: return 180.0f;
    case EBBBLocomotionDirection4::Forward:
    default:                                 return 0.0f;
    }
}

EBBBLocomotionDirection8 UBBBLocomotionAnimSet::SelectDirection8(
    const float RelativeAngleDegrees,
    const EBBBLocomotionDirection8 Previous,
    const float HysteresisDegrees)
{
    const float Norm = FMath::UnwindDegrees(RelativeAngleDegrees);
    const float PrevAngle = GetAuthoredAngle8(Previous);
    const float DeltaFromPrev = FMath::Abs(FMath::FindDeltaAngleDegrees(PrevAngle, Norm));
    if (DeltaFromPrev <= 22.5f + FMath::Max(HysteresisDegrees, 0.0f))
    {
        return Previous;
    }

    if (Norm >= -22.5f && Norm < 22.5f)
    {
        return EBBBLocomotionDirection8::Forward;
    }
    if (Norm >= 22.5f && Norm < 67.5f)
    {
        return EBBBLocomotionDirection8::ForwardRight;
    }
    if (Norm >= 67.5f && Norm < 112.5f)
    {
        return EBBBLocomotionDirection8::Right;
    }
    if (Norm >= 112.5f && Norm < 157.5f)
    {
        return EBBBLocomotionDirection8::BackwardRight;
    }
    if (Norm >= -67.5f && Norm < -22.5f)
    {
        return EBBBLocomotionDirection8::ForwardLeft;
    }
    if (Norm >= -112.5f && Norm < -67.5f)
    {
        return EBBBLocomotionDirection8::Left;
    }
    if (Norm >= -157.5f && Norm < -112.5f)
    {
        return EBBBLocomotionDirection8::BackwardLeft;
    }
    return EBBBLocomotionDirection8::Backward;
}

EBBBLocomotionDirection4 UBBBLocomotionAnimSet::SelectDirection4(
    const float RelativeAngleDegrees,
    const EBBBLocomotionDirection4 Previous,
    const float HysteresisDegrees)
{
    const float Norm = FMath::UnwindDegrees(RelativeAngleDegrees);
    const float PrevAngle = GetAuthoredAngle4(Previous);
    const float DeltaFromPrev = FMath::Abs(FMath::FindDeltaAngleDegrees(PrevAngle, Norm));
    if (DeltaFromPrev <= 45.0f + FMath::Max(HysteresisDegrees, 0.0f))
    {
        return Previous;
    }

    if (Norm >= -45.0f && Norm <= 45.0f)
    {
        return EBBBLocomotionDirection4::Forward;
    }
    if (Norm > 45.0f && Norm < 135.0f)
    {
        return EBBBLocomotionDirection4::Right;
    }
    if (Norm < -45.0f && Norm > -135.0f)
    {
        return EBBBLocomotionDirection4::Left;
    }
    return EBBBLocomotionDirection4::Backward;
}
