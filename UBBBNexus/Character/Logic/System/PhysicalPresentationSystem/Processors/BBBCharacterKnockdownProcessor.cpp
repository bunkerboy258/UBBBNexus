#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/Processors/BBBCharacterKnockdownProcessor.h"

#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/DomainData/Context/BBBCharacterPhysicalPresentationUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Character/Config/BBBCharacterConfig.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicsEngine/BodyInstance.h"

void FBBBCharacterKnockdownProcessor::Update(FBBBCharacterPhysicalPresentationUpdateContext &Context) const
{
    if (Context.Data.External.ReadNetworkIdentityState().bIsMirror)
    {
        return;
    }
    auto &State = Context.Data.PhysicalPresentation.PhysicalPresentationState;
    const auto &Life = Context.Data.Life.ReadLifeState();
    const auto &Hit = Context.Data.Life.ReadHitState();
    const double Now = Context.Data.External.ReadWorldState().WorldTimeSeconds;
    if (!Life.bInitialized)
    {
        State.ImpactReleaseAt = 0;
        State.PendingImpactVelocity = FVector::ZeroVector;
        return;
    }
    // 同一次受击的结果可能保留好几帧 按编号只处理一次
    if (Hit.ImpactSerial > State.ImpactSerial)
    {
        State.ImpactSerial = Hit.ImpactSerial;
        const FVector Velocity = Hit.ImpactVelocity + Hit.ImpactImpulse / FMath::Max(1.0f, Context.Mesh.GetMass());
        if (Hit.ImpactHoldSeconds > 0 || !Velocity.IsNearlyZero())
        {
            if (!State.bRagdoll && Now < State.KnockdownImmuneUntil)
            {
                // 起身后短暂防连倒保护期内不再重复进布娃娃（伤害照常结算）
            }
            else if (State.bRagdoll)
            {
                // 已在布娃娃中：单次倒地总时长封顶 2.6s，防止特感连击无限续杯锁死在地面
                constexpr double MaxSingleKnockdownSeconds = 2.6;
                const double CapRelease = (State.RagdollEnteredAt > 0.0 ? State.RagdollEnteredAt : Now) + MaxSingleKnockdownSeconds;
                if (Now < CapRelease && !State.bGetUpRequested)
                {
                    const double DesiredRelease = Now + FMath::Clamp(Hit.ImpactHoldSeconds, 0.2f, 2.0f);
                    State.ImpactReleaseAt = FMath::Min(CapRelease, FMath::Max(State.ImpactReleaseAt, DesiredRelease));
                    // 禁止在布娃娃中把连击击飞速度无限累加，改为封顶覆盖防止被特感拍飞几十米
                    FVector ClampedVel = Velocity;
                    const FVector Horizontal = FVector(ClampedVel.X, ClampedVel.Y, 0.0).GetClampedToMaxSize(480.0);
                    ClampedVel = FVector(Horizontal.X, Horizontal.Y, FMath::Clamp(ClampedVel.Z, -300.0, 160.0));
                    if (FBodyInstance* Pelvis = Context.Mesh.GetBodyInstance(TEXT("pelvis")))
                    {
                        const FVector Blended = Pelvis->GetUnrealWorldVelocity() * 0.35 + ClampedVel * 0.65;
                        const FVector BlendedH = FVector(Blended.X, Blended.Y, 0.0).GetClampedToMaxSize(520.0);
                        ClampedVel = FVector(BlendedH.X, BlendedH.Y, FMath::Clamp(Blended.Z, -300.0, 180.0));
                    }
                    Context.Mesh.SetAllPhysicsLinearVelocity(ClampedVel, false);
                    Context.Mesh.WakeAllRigidBodies();
                }
            }
            else
            {
                State.RagdollEnteredAt = Now;
                State.GetUpWaitSince = -1.0;
                State.ImpactReleaseAt = Now + FMath::Clamp(Hit.ImpactHoldSeconds, 0.2f, 2.2f);
                State.bGetUpRequested = false;
                State.bGetUpComplete = false;
                State.PendingImpactVelocity = Velocity;
                State.bRagdollRequested = true;
            }
        }
    }
    if (State.ImpactReleaseAt > 0 && Now >= State.ImpactReleaseAt && State.bRagdoll)
    {
        State.bGetUpRequested = Life.Phase == EBBBCharacterLifePhase::Alive;
        State.ImpactReleaseAt = 0;
        State.GetUpWaitSince = Now;
    }
    if (State.bRagdoll && State.bGetUpRequested && !State.bCanGetUp && Life.Phase == EBBBCharacterLifePhase::Alive)
    {
        // 进入起身等待期后主动衰减平地滑行速度，避免高初速在平地上滑行过久或微抖导致迟迟起不来
        if (FBodyInstance* Pelvis = Context.Mesh.GetBodyInstance(TEXT("pelvis")))
        {
            const FVector CurVel = Pelvis->GetUnrealWorldVelocity();
            const FVector CurAng = Pelvis->GetUnrealWorldAngularVelocityInRadians();
            if (CurVel.Z > -150.0f && CurVel.Z < 120.0f)
            {
                Context.Mesh.SetAllPhysicsLinearVelocity(CurVel * 0.84f, false);
                Context.Mesh.SetAllPhysicsAngularVelocityInRadians(CurAng * 0.78f, false);
            }
        }
    }
}
