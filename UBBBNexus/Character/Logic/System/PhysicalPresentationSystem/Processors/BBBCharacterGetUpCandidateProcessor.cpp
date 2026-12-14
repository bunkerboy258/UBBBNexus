#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/Processors/BBBCharacterGetUpCandidateProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/DomainData/Context/BBBCharacterPhysicalPresentationUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "NavigationSystem.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Engine/World.h"

void FBBBCharacterGetUpCandidateProcessor::Update(FBBBCharacterPhysicalPresentationUpdateContext &Context) const
{
    auto &State = Context.Data.PhysicalPresentation.PhysicalPresentationState;
    State.bCanGetUp = false;
    const double PreviousStableSince = State.FallGetUpStableSince;
    State.FallGetUpStableSince = -1.0;
    const double Now = Context.Data.External.ReadWorldState().WorldTimeSeconds;
    const auto &Life = Context.Data.Life.ReadLifeState();
    if (!State.bRagdoll || Life.Phase == EBBBCharacterLifePhase::Dead
        || Context.Data.External.ReadNetworkIdentityState().bIsMirror
        || Now < State.ImpactReleaseAt || (State.bFallRagdoll && !State.bFallLanded))
    {
        return;
    }
    const bool bTimedOutWait = State.bGetUpRequested && State.GetUpWaitSince > 0.0
        && Now >= State.GetUpWaitSince + 1.2;
    const auto IsBodyMoving = [](const FBodyInstance &Body)
    {
        return Body.GetUnrealWorldVelocity().SizeSquared() > FMath::Square(120.0f)
            || Body.GetUnrealWorldAngularVelocityInRadians().SizeSquared() > FMath::Square(PI);
    };
    const FBodyInstance *Body = Context.Mesh.GetBodyInstance(TEXT("pelvis"));
    UWorld *World = Context.Character.GetWorld();
    if (!Body || !World || (!bTimedOutWait && IsBodyMoving(*Body)))
    {
        return;
    }
    if (State.bFallRagdoll && !bTimedOutWait)
    {
        // 骨盆短暂停住时 躯干仍可能在撞地后翻转
        for (const FName Bone : {FName(TEXT("spine_01")), FName(TEXT("spine_02")), FName(TEXT("spine_03"))})
        {
            const FBodyInstance *Spine = Context.Mesh.GetBodyInstance(Bone);
            if (Spine && IsBodyMoving(*Spine))
            {
                return;
            }
        }
    }

    FCollisionQueryParams Query(SCENE_QUERY_STAT(BBBGetUpSpace), false, &Context.Character);
    TArray<AActor *> Attached;
    Context.Character.GetAttachedActors(Attached, true, true);
    Query.AddIgnoredActors(Attached);
    const auto &Config = Context.Character.GetCharacterConfig().Locomotion;
    const auto *Capsule = Context.Character.GetCapsuleComponent();
    const float Scale = Capsule->GetShapeScale();
    const FVector Pelvis = Body->GetUnrealWorldTransform().GetLocation();
    // 起身地面与站立空间只校验实体阻挡几何（排除纯触发重叠盒、僵尸与物理碎块），并在贴墙/箱体角落时自动向周边寻找合法起身空位
    FCollisionObjectQueryParams WorldGeoParams;
    WorldGeoParams.AddObjectTypesToQuery(ECC_WorldStatic);
    WorldGeoParams.AddObjectTypesToQuery(ECC_WorldDynamic);
    FCollisionResponseParams SolidGeoResponse(ECR_Ignore);
    SolidGeoResponse.CollisionResponse.SetResponse(ECC_WorldStatic, ECR_Block);
    SolidGeoResponse.CollisionResponse.SetResponse(ECC_WorldDynamic, ECR_Block);
    const float MinFloorNormalZ = FMath::Cos(FMath::DegreesToRadians(Config.WalkableFloorAngle));
    const float ActorYaw = Context.Character.GetActorRotation().Yaw;
    const FVector ActorScale = Context.Character.GetActorScale3D();
    const bool bWantsCrouch = Context.Data.Parse.ReadControlState().bCrouch;

    const auto TryCandidateAt = [&](const FVector &ProbeXY, const bool bRequireLineOfSight)
    {
        FHitResult Ground;
        if (!World->LineTraceSingleByObjectType(Ground, ProbeXY + FVector(0, 0, 55), ProbeXY - FVector(0, 0, 180),
            WorldGeoParams, Query) || Ground.ImpactNormal.Z < MinFloorNormalZ)
        {
            return false;
        }
        if (bRequireLineOfSight && FVector::DistSquared2D(Pelvis, Ground.ImpactPoint) > FMath::Square(15.0f))
        {
            FHitResult WallHit;
            if (World->LineTraceSingleByObjectType(WallHit, Pelvis + FVector(0, 0, 32),
                Ground.ImpactPoint + FVector(0, 0, 32), WorldGeoParams, Query))
            {
                return false;
            }
        }
        const auto FitsHeight = [&](const float HalfHeight)
        {
            const FVector Center = Ground.ImpactPoint + FVector(0, 0, HalfHeight * Scale + 2.0f);
            const FCollisionShape Shape = FCollisionShape::MakeCapsule(Config.CapsuleRadius * Scale, HalfHeight * Scale);
            if (World->OverlapBlockingTestByChannel(Center, FQuat::Identity, ECC_Pawn, Shape, Query, SolidGeoResponse))
            {
                return false;
            }
            State.GetUpTransform = FTransform(FRotator(0, ActorYaw, 0), Center, ActorScale);
            return true;
        };
        if (!bWantsCrouch && FitsHeight(Config.CapsuleHalfHeight))
        {
            State.bGetUpCrouched = false;
            return true;
        }
        if (FitsHeight(Config.CrouchedHalfHeight))
        {
            State.bGetUpCrouched = true;
            return true;
        }
        return false;
    };

    // 优先在身体所在的位置起身 被墙角卡住时再一圈圈往外找
    bool bFoundSpot = TryCandidateAt(Pelvis, false);
    if (!bFoundSpot)
    {
        static constexpr float Radii[] = { 48.0f, 96.0f, 148.0f, 210.0f, 280.0f };
        const int32 MaxRingCount = bTimedOutWait ? 5 : 3;
        for (int32 Ring = 0; Ring < MaxRingCount && !bFoundSpot; ++Ring)
        {
            const float R = Radii[Ring];
            for (int32 DirIdx = 0; DirIdx < 8; ++DirIdx)
            {
                const float Rad = FMath::DegreesToRadians(DirIdx * 45.0f);
                const FVector Probe = Pelvis + FVector(FMath::Cos(Rad) * R, FMath::Sin(Rad) * R, 0.0f);
                if (TryCandidateAt(Probe, !bTimedOutWait))
                {
                    bFoundSpot = true;
                    break;
                }
            }
        }
    }
    // 等待超时后再试导航面上的位置 仍要通过同样的空间检查
    if (!bFoundSpot && bTimedOutWait)
    {
        // 被撞进极端死角超过 1.2s 仍被箱体/石头卡住时，投影到最近可达导航面兜底起身
        if (UNavigationSystemV1 *NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
        {
            FNavLocation NavLoc;
            if (NavSys->ProjectPointToNavigation(Pelvis, NavLoc, FVector(420.0, 420.0, 320.0)))
            {
                bFoundSpot = TryCandidateAt(NavLoc.Location + FVector(0, 0, 20), false);
            }
        }
    }
    if (!bFoundSpot)
    {
        return;
    }
    if (State.bFallRagdoll)
    {
        constexpr double FallGetUpStableSeconds = 0.2;
        State.FallGetUpStableSince = PreviousStableSince >= 0.0 ? PreviousStableSince : Now;
        if (Now - State.FallGetUpStableSince < FallGetUpStableSeconds)
        {
            return;
        }
    }
    State.bCanGetUp = true;
}
