#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/Processors/BBBCharacterAimTargetProcessor.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentDefinition.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/States/BBBCharacterControlState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/DomainData/States/BBBAimState.h"

void FBBBCharacterAimTargetProcessor::Update(
    const ABBBCharacter &Character, const FBBBCharacterControlState &Control, FBBBAimState &State, const bool bActionsAllowed) const
{
    State.AimTargetWorld = Control.AimTargetWorld;
    State.PoseAimTargetWorld = Control.AimTargetWorld;

    ABBBEquipment *Equipment = Character.GetHeldEquipment();
    const UBBBEquipmentDefinition *Definition = IsValid(Equipment) ? Equipment->GetDefinition() : nullptr;
    FTransform Muzzle;
    if (!bActionsAllowed || !Control.AimRayDirection.IsNormalized() || !IsValid(Definition)
        || Definition->MinTargetDistance <= 0.0f || !Equipment->TryGetMuzzleTransform(Muzzle))
    {
        State.DepthEquipment.Reset();
        return;
    }

    const double Depth = FVector::DotProduct(Control.AimTargetWorld - Control.AimRayOrigin, Control.AimRayDirection);
    if (!FMath::IsFinite(Depth) || Depth <= UE_KINDA_SMALL_NUMBER)
    {
        State.DepthEquipment.Reset();
        return;
    }

    const double Radius = Definition->MinTargetDistance;
    const bool bNear = FVector::DistSquared(Control.AimTargetWorld, Muzzle.GetLocation()) <= FMath::Square(Radius);
    if (Equipment != State.DepthEquipment.Get())
    {
        State.DepthEquipment = Equipment;
        State.PoseDepth = Depth;
        State.AcceptedDepth = Depth;
        State.bAcceptedNear = bNear;
        State.PendingDirection = 0;
        State.BlendSince = -1.0;
        return;
    }

    const FBBBAimAnimationConfig &Config = Character.GetCharacterConfig().AimAnimation;
    const double Now = Character.GetWorld()->GetTimeSeconds();
    const double DepthChange = Depth - State.AcceptedDepth;
    // 只确认涉及近景且大于四分之一安全距离的变化 连续小幅移动直接跟随
    const bool bJump = (bNear || State.bAcceptedNear) && FMath::Abs(DepthChange) > Radius * 0.25;
    bool bAccept = true;
    if (bJump)
    {
        const int32 Direction = DepthChange > 0.0 ? 1 : -1;
        if (State.PendingDirection != Direction)
        {
            State.PendingDirection = Direction;
            State.PendingSince = Now;
        }

        const double ConfirmAt = State.PendingSince + FMath::Max(0.0f, Config.DepthConfirmSeconds);
        bAccept = Now >= ConfirmAt;
        if (bAccept)
        {
            State.BlendStartDepth = State.PoseDepth;
            State.BlendSince = ConfirmAt;
        }
    }

    if (bAccept)
    {
        State.PendingDirection = 0;
        State.AcceptedDepth = Depth;
        State.bAcceptedNear = bNear;
    }

    State.PoseDepth = State.AcceptedDepth;
    if (State.BlendSince >= 0.0)
    {
        const double Elapsed = Now - State.BlendSince;
        if (Elapsed < Config.DepthBlendSeconds)
        {
            const double Alpha = FMath::SmoothStep(0.0, 1.0, Elapsed / Config.DepthBlendSeconds);
            // 逆深度插值使远近切换时的视差变化均匀
            State.PoseDepth = 1.0 / FMath::Lerp(1.0 / State.BlendStartDepth, 1.0 / State.AcceptedDepth, Alpha);
        }
        else
        {
            State.BlendSince = -1.0;
        }
    }

    if (State.PoseDepth != Depth)
    {
        State.PoseAimTargetWorld = Control.AimRayOrigin + Control.AimRayDirection * State.PoseDepth;
    }
}
