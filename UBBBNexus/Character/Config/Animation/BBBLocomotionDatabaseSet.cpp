#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBLocomotionDatabaseSet.h"
#include "PoseSearch/PoseSearchDatabase.h"

namespace
{
inline void AppendIfValid(TArray<UPoseSearchDatabase *> &OutDatabases, UPoseSearchDatabase *Database)
{
    if (Database)
    {
        OutDatabases.Add(Database);
    }
}
}

void UBBBLocomotionDatabaseSet::CollectDatabasesForState(
    const FName StateName,
    const float Speed2D,
    const bool bAiming,
    const bool bIsStarting,
    const bool bIsPivoting,
    const bool bShouldTurnInPlace,
    const bool bShouldSpinTransition,
    const bool bJustLandedLight,
    const bool bJustLandedHeavy,
    const float TimeToLand,
    TArray<UPoseSearchDatabase *> &OutDatabases) const
{
    OutDatabases.Reset();

    static const FName NameStandIdle(TEXT("StandIdle"));
    static const FName NameStandWalk(TEXT("StandWalk"));
    static const FName NameStandRun(TEXT("StandRun"));
    static const FName NameStandSprint(TEXT("StandSprint"));
    static const FName NameCrouchIdle(TEXT("CrouchIdle"));
    static const FName NameCrouchWalk(TEXT("CrouchWalk"));
    static const FName NameInAir(TEXT("InAir"));

    const bool bNotLanding = !bJustLandedLight && !bJustLandedHeavy;

    if (StateName == NameStandIdle)
    {
        if (bJustLandedHeavy && !bJustLandedLight)
        {
            AppendIfValid(OutDatabases, StandIdleLandsHeavy);
            return;
        }
        if (bJustLandedLight && !bJustLandedHeavy)
        {
            AppendIfValid(OutDatabases, StandIdleLandsLight);
            return;
        }
        if (bNotLanding)
        {
            if (Speed2D <= 20.0f && !bShouldTurnInPlace)
            {
                AppendIfValid(OutDatabases, StandIdles);
            }
            if (Speed2D >= 20.0f)
            {
                AppendIfValid(OutDatabases, StandWalkStops);
            }
            if (Speed2D >= 100.0f)
            {
                AppendIfValid(OutDatabases, StandRunStops);
            }
            if (Speed2D >= 550.0f)
            {
                AppendIfValid(OutDatabases, StandSprintStops);
            }
            if (bShouldTurnInPlace)
            {
                UPoseSearchDatabase *TurnDB = (bAiming && StandTurnInPlaceAim)
                    ? StandTurnInPlaceAim.Get()
                    : StandTurnInPlace.Get();
                AppendIfValid(OutDatabases, TurnDB);
            }
        }
        return;
    }

    if (StateName == NameStandWalk)
    {
        if (bNotLanding)
        {
            if (bIsPivoting && StandWalkPivots)
            {
                AppendIfValid(OutDatabases, StandWalkPivots);
            }
            else if (bShouldSpinTransition && StandWalkSpinTransition)
            {
                AppendIfValid(OutDatabases, StandWalkSpinTransition);
            }
            else
            {
                if (bIsStarting)
                {
                    AppendIfValid(OutDatabases, StandWalkStarts);
                }
                AppendIfValid(OutDatabases, StandWalkLoops);
            }
        }
        if (bJustLandedLight && !bJustLandedHeavy)
        {
            AppendIfValid(OutDatabases, StandWalkLandsLight);
        }
        if (bJustLandedHeavy && !bJustLandedLight)
        {
            AppendIfValid(OutDatabases, StandWalkLandsHeavy);
        }
        return;
    }

    if (StateName == NameStandRun)
    {
        if (bNotLanding)
        {
            if (bIsPivoting && StandRunPivots)
            {
                AppendIfValid(OutDatabases, StandRunPivots);
            }
            else if (bShouldSpinTransition && StandRunSpinTransition)
            {
                AppendIfValid(OutDatabases, StandRunSpinTransition);
            }
            else
            {
                if (bIsStarting)
                {
                    AppendIfValid(OutDatabases, StandRunStarts);
                }
                AppendIfValid(OutDatabases, StandRunLoops);
            }
        }
        if (bJustLandedLight && !bJustLandedHeavy)
        {
            AppendIfValid(OutDatabases, StandRunLandsLight);
        }
        if (bJustLandedHeavy && !bJustLandedLight)
        {
            AppendIfValid(OutDatabases, StandRunLandsHeavy);
        }
        return;
    }

    if (StateName == NameStandSprint)
    {
        if (!bIsPivoting)
        {
            AppendIfValid(OutDatabases, StandSprintLoops);
            if (bIsStarting)
            {
                AppendIfValid(OutDatabases, StandSprintStarts);
            }
        }
        else
        {
            AppendIfValid(OutDatabases, StandSprintPivots);
        }
        if (bJustLandedLight && !bJustLandedHeavy)
        {
            AppendIfValid(OutDatabases, StandSprintLandsLight);
        }
        if (bJustLandedHeavy && !bJustLandedLight)
        {
            AppendIfValid(OutDatabases, StandSprintLandsHeavy);
        }
        return;
    }

    if (StateName == NameCrouchIdle)
    {
        if (Speed2D <= 20.0f && !bShouldTurnInPlace)
        {
            AppendIfValid(OutDatabases, CrouchIdles);
        }
        if (Speed2D >= 20.0f)
        {
            AppendIfValid(OutDatabases, CrouchWalkStops);
        }
        if (bShouldTurnInPlace)
        {
            AppendIfValid(OutDatabases, CrouchTurnInPlace);
        }
        return;
    }

    if (StateName == NameCrouchWalk)
    {
        if (bIsPivoting && CrouchWalkPivots)
        {
            AppendIfValid(OutDatabases, CrouchWalkPivots);
        }
        else
        {
            if (bIsStarting)
            {
                AppendIfValid(OutDatabases, CrouchWalkStarts);
            }
            AppendIfValid(OutDatabases, CrouchWalkLoops);
        }
        return;
    }

    if (StateName == NameInAir)
    {
        AppendIfValid(OutDatabases, Jumps);
        if (TimeToLand >= 1.2f)
        {
            AppendIfValid(OutDatabases, JumpsFar);
        }
    }
}
