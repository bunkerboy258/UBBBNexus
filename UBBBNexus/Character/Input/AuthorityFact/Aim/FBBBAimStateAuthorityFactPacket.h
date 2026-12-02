#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

struct FBBBAimStateAuthorityFactPacket final
{
    /** 是否保持瞄准 */
    bool bIsAiming = false;

    /** 控制端已形成的开火表现意图 */
    bool bFire = false;

    /** 世界空间瞄准目标 */
    FVector AimTargetWorld = FVector::ZeroVector;

    /** 角色实际交给动画的世界空间瞄准点 */
    FVector PoseAimTargetWorld = FVector::ZeroVector;

    bool IsValid() const
    {
        return !AimTargetWorld.ContainsNaN() && !PoseAimTargetWorld.ContainsNaN();
    }

    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return true;
    }

    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.Aim.bIsAiming = bIsAiming;
        Context.Aim.AimTargetWorld = AimTargetWorld;
        Context.Aim.PoseAimTargetWorld = PoseAimTargetWorld;
        Context.Aim.DepthEquipment.Reset();
        if (Context.bIsMirror)
        {
            Context.Control.bFire = bFire;
        }
    }
};
