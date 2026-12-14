#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/Processors/BBBCharacterPhysicalPresentationProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/DomainData/Context/BBBCharacterPhysicalPresentationUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/Processors/BBBCharacterHitReactionComponent.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Character/Config/BBBCharacterConfig.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/BodyInstance.h"
#include "HitReactProfile.h"

void FBBBCharacterPhysicalPresentationProcessor::Update(FBBBCharacterPhysicalPresentationUpdateContext &Context) const
{
    auto &State = Context.Data.PhysicalPresentation.PhysicalPresentationState;
    const auto &Life = Context.Data.Life.ReadLifeState();
    const auto &Hit = Context.Data.Life.ReadHitState();
    if (!Life.bInitialized)
    {
        return;
    }
    // 身体已经交给物理模拟时 先处理全身状态 避免局部受力重复接管
    if (State.bRagdoll)
    {
        const auto &Snapshot = State.RagdollSnapshot;
        if (Context.Data.External.ReadNetworkIdentityState().bIsMirror
            && Snapshot.Revision > State.AppliedRagdollRevision)
        {
            // 只还原身体锚点与线速度 四肢仍由本机物理求解 不重演历史冲量
            const FBodyInstance *Pelvis = Context.Mesh.GetBodyInstance(TEXT("pelvis"));
            if (Pelvis)
            {
                const FVector Delta = Snapshot.PelvisLocation - Pelvis->GetUnrealWorldTransform().GetLocation();
                Context.Mesh.AddWorldOffset(Delta, false, nullptr, ETeleportType::TeleportPhysics);
                Context.Mesh.SetAllPhysicsLinearVelocity(Snapshot.Velocity);
                State.AppliedRagdollRevision = Snapshot.Revision;
            }
        }
        return;
    }
    UPhysicsAsset *Asset = Context.Mesh.GetPhysicsAsset();
    if (!ensureMsgf(Asset, TEXT("角色物理表现缺少 PhysicsAsset %s"), *Context.Character.GetName()))
    {
        return;
    }
    if (State.bRagdollRequested || Life.Phase == EBBBCharacterLifePhase::Dead)
    {
        if (!ensureMsgf(Context.Mesh.GetBodyInstance(TEXT("pelvis")),
            TEXT("角色布娃娃缺少 pelvis 刚体 %s"), *Context.Character.GetName()))
        {
            State.bRagdollRequested = false;
            return;
        }
        // 本阶段在 CMC 停止之前执行 先继承已经成立的运动速度
        const bool bRestored = Context.Data.External.ReadNetworkIdentityState().bIsMirror
            && State.RagdollSnapshot.Revision > 0;
        FVector RawVelocity = bRestored ? State.RagdollSnapshot.Velocity
            : Context.Character.GetVelocity() + State.PendingImpactVelocity;
        if (!bRestored)
        {
            const FVector ClampedH = FVector(RawVelocity.X, RawVelocity.Y, 0.0).GetClampedToMaxSize(820.0);
            RawVelocity = FVector(ClampedH.X, ClampedH.Y, FMath::Clamp(RawVelocity.Z, -600.0, 300.0));
        }
        const FVector Velocity = RawVelocity;
        State.PendingImpactVelocity = FVector::ZeroVector;
        Context.HitReaction.ClearSimulation();
        Context.PhysicalAnimation.SetComponentTickEnabled(false);
        // 释放局部受击的目标刚体与驱动约束 由全身物理独立接管
        Context.PhysicalAnimation.SetSkeletalMeshComponent(nullptr);
        // 脱离胶囊后 锚点跟随不会再次搬动物理身体
        Context.Mesh.DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        // 自由布娃娃不再求值动画与通知 不停止或清空任何蒙太奇槽位
        Context.Mesh.bPauseAnims = true;
        Context.Mesh.SetCollisionProfileName(TEXT("Ragdoll"));
        Context.Mesh.SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
        // 布娃娃身体不阻挡相机探测 避免弹簧臂被身体顶回角色内部
        Context.Mesh.SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
        Context.Mesh.SetAllBodiesSimulatePhysics(true);
        Context.Mesh.SetAllBodiesPhysicsBlendWeight(1.0f);
        Context.Mesh.SetSimulatePhysics(true);
        // 局部受击资产关闭了重力 全身布娃娃必须逐刚体重新开启
        Context.Mesh.SetEnableGravityOnAllBodiesBelow(true, NAME_None);
        Context.Mesh.SetAllPhysicsLinearVelocity(Velocity);
        if (!bRestored)
        {
            const float UpperScale = Context.Character.GetCharacterConfig().LethalUpperBodyImpulseScale;
            const FVector HorizontalDir = Velocity.GetSafeNormal2D();
            if (UpperScale > 0.0f && !HorizontalDir.IsNearlyZero())
            {
                // 对上半身与左臂施加额外速度脉冲 形成后仰翻倒张力 右臂排除以保留持枪侧稳定
                const FVector UpperImpulse = HorizontalDir * (Velocity.Size2D() * UpperScale) + FVector::UpVector * 60.0f;
                for (const FName BoneName : {TEXT("spine_02"), TEXT("spine_03"), TEXT("head")})
                {
                    if (const FBodyInstance *Body = Context.Mesh.GetBodyInstance(BoneName); Body && Body->IsInstanceSimulatingPhysics())
                    {
                        Context.Mesh.AddImpulse(UpperImpulse, BoneName, true);
                    }
                }
                const FVector ArmImpulse = UpperImpulse * 0.5f;
                if (const FBodyInstance *ArmBody = Context.Mesh.GetBodyInstance(TEXT("upperarm_l"));
                    ArmBody && ArmBody->IsInstanceSimulatingPhysics())
                {
                    Context.Mesh.AddImpulse(ArmImpulse, TEXT("upperarm_l"), true);
                }
            }
        }
        Context.Mesh.WakeAllRigidBodies();
        State.bRagdoll = true;
        State.bRagdollRequested = false;
        State.bGetUpRequested = false;
        State.bGetUpComplete = false;
        if (!bRestored)
        {
            auto &Snapshot = State.RagdollSnapshot;
            Snapshot.Phase = EBBBCharacterPhysicalPhase::Ragdoll;
            Snapshot.GetUpMontage = nullptr;
            Snapshot.GetUpPosition = 0.0f;
            ++Snapshot.Episode;
            ++Snapshot.Transition;
            ++Snapshot.Revision;
        }
        State.PelvisLocation = Context.Mesh.GetBodyInstance(TEXT("pelvis"))->GetUnrealWorldTransform().GetLocation();
        if (bRestored)
        {
            Context.Mesh.AddWorldOffset(State.RagdollSnapshot.PelvisLocation - State.PelvisLocation,
                false, nullptr, ETeleportType::TeleportPhysics);
            State.PelvisLocation = State.RagdollSnapshot.PelvisLocation;
            State.AppliedRagdollRevision = State.RagdollSnapshot.Revision;
        }
        State.HitSerial = Hit.Serial;
        return;
    }
    if (State.RagdollSnapshot.Phase == EBBBCharacterPhysicalPhase::Recovering
        || Hit.Serial == 0 || Hit.Serial <= State.HitSerial)
    {
        return;
    }
    const double Age = Context.Data.External.ReadWorldState().WorldTimeSeconds - Hit.Time;
    if (Age > 0.25 || Hit.Direction.IsNearlyZero())
    {
        State.HitSerial = Hit.Serial;
        return;
    }

    FName Bone = Hit.Bone;
    while (!Bone.IsNone() && Asset->FindBodyIndex(Bone) == INDEX_NONE)
    {
        Bone = Context.Mesh.GetParentBone(Bone);
    }
    if (Bone.IsNone() || Bone == TEXT("root") || Bone == TEXT("pelvis"))
    {
        Bone = TEXT("spine_02");
    }
    // 双臂已禁用程序化模拟 命中臂链时改打躯干 避免受击被吞
    {
        const FString BoneString = Bone.ToString();
        if (BoneString.StartsWith(TEXT("clavicle_")) || BoneString.StartsWith(TEXT("upperarm_"))
            || BoneString.StartsWith(TEXT("lowerarm_")) || BoneString.StartsWith(TEXT("hand_")))
        {
            Bone = TEXT("spine_02");
        }
    }
    if (!ensureMsgf(Asset->FindBodyIndex(Bone) != INDEX_NONE && !Context.HitReaction.AvailableProfiles.IsEmpty(),
                    TEXT("角色受击缺少刚体或 Profile %s"), *Context.Character.GetName()))
    {
        return;
    }

    FHitReactImpulseParams Impulse;
    Impulse.LinearImpulse.bApplyImpulse = true;
    Impulse.LinearImpulse.Impulse = Life.Phase == EBBBCharacterLifePhase::Downed ? 700.0f : 1400.0f;
    Impulse.AngularImpulse.bApplyImpulse = true;
    Impulse.AngularImpulse.Impulse = Life.Phase == EBBBCharacterLifePhase::Downed ? 1600.0f : 3200.0f;
    FHitReactImpulse_WorldParams World;
    World.LinearDirection = Hit.Direction;
    World.AngularDirection = FVector::CrossProduct(FVector::UpVector, Hit.Direction).GetSafeNormal();
    const FHitReactInputParams Params(Context.HitReaction.AvailableProfiles[0], Bone, true);
    if (Context.HitReaction.HitReact(Params, Impulse, World))
    {
        Context.PhysicalAnimation.SetComponentTickEnabled(true);
        State.HitSerial = Hit.Serial;
    }
}
