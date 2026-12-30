#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBLocomotionAnimSet.h"

const FBBBStrideDirection *FBBBStrideSet::Find(const EBBBLocomotionDirection8 Direction) const
{
    return Directions.FindByPredicate([Direction](const FBBBStrideDirection &Entry)
    {
        return Entry.Direction == Direction;
    });
}

const FBBBBodyPosture &UBBBLocomotionAnimSet::Posture(bool bLow, bool bShouldered) const
{
    if (bLow)
    {
        return bShouldered ? LowRaised : Crouched;
    }

    return bShouldered ? Raised : Stand;
}

const FBBBStrideSet &UBBBLocomotionAnimSet::Strides(bool bLow, bool bRun, bool bShouldered) const
{
    if (bLow)
    {
        return bShouldered ? LowWalkRaised : LowWalk;
    }
    if (bRun)
    {
        return bShouldered ? JogRaised : Jog;
    }

    return bShouldered ? WalkRaised : Walk;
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
