#include "BBBMonsterGibPresentationSubsystem.h"

#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Actor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSoundPresentationDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterGoreDefinition.h"

bool UBBBMonsterGibPresentationSubsystem::BuildDetachedPose(const FReferenceSkeleton& SourceSkeleton,
    TConstArrayView<FTransform> ComponentPose, const FReferenceSkeleton& PartSkeleton,
    TArray<FTransform>& LocalPose)
{
    LocalPose.Reset();
    if (ComponentPose.Num() != SourceSkeleton.GetNum())
    {
        return false;
    }
    LocalPose.Reserve(PartSkeleton.GetNum());
    // 用骨骼对应关系从当前身体取姿势 不能假定精简模型和原骨架下标一致
    for (int32 Index = 0; Index < PartSkeleton.GetNum(); ++Index)
    {
        const int32 SourceIndex = SourceSkeleton.FindBoneIndex(PartSkeleton.GetBoneName(Index));
        const int32 Parent = PartSkeleton.GetParentIndex(Index);
        const int32 SourceParent = Parent == INDEX_NONE ? INDEX_NONE
            : SourceSkeleton.FindBoneIndex(PartSkeleton.GetBoneName(Parent));
        if (!ComponentPose.IsValidIndex(SourceIndex)
            || (Parent != INDEX_NONE && !ComponentPose.IsValidIndex(SourceParent)))
        {
            LocalPose.Reset();
            return false;
        }
        const FTransform Local = Parent == INDEX_NONE ? ComponentPose[SourceIndex]
            : ComponentPose[SourceIndex].GetRelativeTransform(ComponentPose[SourceParent]);
        if (Local.ContainsNaN())
        {
            LocalPose.Reset();
            return false;
        }
        LocalPose.Add(Local);
    }
    return true;
}

namespace
{
    constexpr int32 MaximumSimulating = 32;
    constexpr int32 MaximumSettled = 128;

    float ViewDistanceSquared(const UWorld& World, const FVector& Location)
    {
        if (World.WorldType == EWorldType::EditorPreview)
        {
            return 0;
        }
        float Result = TNumericLimits<float>::Max();
        for (auto It = World.GetPlayerControllerIterator(); It; ++It)
        {
            FVector Eye;
            FRotator Rotation;
            if (const auto* Controller = It->Get(); Controller && Controller->IsLocalController())
            {
                Controller->GetPlayerViewPoint(Eye, Rotation);
                Result = FMath::Min(Result, static_cast<float>(FVector::DistSquared(Eye, Location)));
            }
        }
        return Result;
    }
}

int32 UBBBMonsterGibPresentationSubsystem::GetSimulatingCount() const
{
    int32 Result = 0;
    for (int32 Index = 0; Index < Pieces.Num(); ++Index)
    {
        Result += BornAt[Index] >= 0.0f && Pieces[Index]->IsSimulatingPhysics() ? 1 : 0;
    }
    return Result;
}

int32 UBBBMonsterGibPresentationSubsystem::GetSettledCount() const
{
    int32 Result = 0;
    for (int32 Index = 0; Index < Pieces.Num(); ++Index)
    {
        Result += BornAt[Index] >= 0.0f && !Pieces[Index]->IsSimulatingPhysics() ? 1 : 0;
    }
    return Result;
}

void UBBBMonsterGibPresentationSubsystem::ReleaseSlot(const int32 Index)
{
    Pieces[Index]->SetSimulatePhysics(false);
    Pieces[Index]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Pieces[Index]->SetVisibility(false);
    if (Poses[Index])
    {
        Poses[Index]->SetVisibility(false);
    }
    BornAt[Index] = -1.0f;
    StableSince[Index] = -1.0f;
    LandingPlayed[Index] = false;
    SoundConfigs[Index] = nullptr;
    PresentationConfigs[Index] = nullptr;
}

int32 UBBBMonsterGibPresentationSubsystem::GetLandedCount() const
{
    int32 Result = 0;
    for (int32 Index = 0; Index < Pieces.Num(); ++Index)
    {
        Result += BornAt[Index] >= 0.0f && LandingPlayed[Index] ? 1 : 0;
    }
    return Result;
}

int32 UBBBMonsterGibPresentationSubsystem::FindSettledRecycleSlot() const
{
    int32 Result = INDEX_NONE;
    float BestScore = -1.0f;
    const UWorld* World = GetWorld();
    for (int32 Index = 0; World && Index < Pieces.Num(); ++Index)
    {
        if (BornAt[Index] < 0.0f || Pieces[Index]->IsSimulatingPhysics())
        {
            continue;
        }
        const bool bVisible = Pieces[Index]->WasRecentlyRendered(0.2f) || (Poses[Index] && Poses[Index]->WasRecentlyRendered(0.2f));
        const float Score = ViewDistanceSquared(*World, Pieces[Index]->GetComponentLocation())
            + (bVisible ? 0.0f : 100000000.0f) + (World->GetTimeSeconds() - BornAt[Index]) * 1000.0f;
        if (Score > BestScore)
        {
            BestScore = Score;
            Result = Index;
        }
    }
    return Result;
}

void UBBBMonsterGibPresentationSubsystem::Prepare(const UBBBMonsterPresentationDefinition &Settings)
{
    if (GetWorld()->GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender())
    {
        return;
    }
    PreparationSettings = &Settings;
    DesiredSlots = FMath::Max(DesiredSlots, 12);
    if (GetWorld()->WorldType == EWorldType::EditorPreview)
    {
        while (Pieces.Num() < DesiredSlots)
        {
            if (CreateSlot() == INDEX_NONE)
            {
                break;
            }
        }
    }
}

int32 UBBBMonsterGibPresentationSubsystem::CreateSlot()
{
    auto *World = GetWorld();
    if (!ContactMaterial)
    {
        ContactMaterial = NewObject<UPhysicalMaterial>(this);
        ContactMaterial->Friction = 0.65f;
        ContactMaterial->StaticFriction = 0.8f;
        ContactMaterial->Restitution = 0.12f;
    }
    AActor* PoolActor = Pieces.IsEmpty() || !IsValid(Pieces[0]) ? nullptr : Pieces[0]->GetOwner();
    if (!PoolActor)
    {
        FActorSpawnParameters Parameters;
        Parameters.ObjectFlags |= RF_Transient;
        PoolActor = World->SpawnActor<AActor>(Parameters);
        if (!PoolActor)
        {
            return INDEX_NONE;
        }
        PoolActor->SetActorTickEnabled(false);
        PoolActor->SetReplicates(false);
        PoolActor->OnDestroyed.AddUniqueDynamic(this, &UBBBMonsterGibPresentationSubsystem::OnPoolDestroyed);
    }
    /** 全池共用载体 UE 碰撞派发要求刚体具有所属 Actor */
    auto* Piece = NewObject<UStaticMeshComponent>(PoolActor);
    PoolActor->AddInstanceComponent(Piece);
    Piece->PrimaryComponentTick.bCanEverTick = false;
    Piece->SetCanEverAffectNavigation(false);
    Piece->SetCollisionObjectType(ECC_PhysicsBody);
    Piece->SetCollisionResponseToAllChannels(ECR_Ignore);
    Piece->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
    Piece->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
    Piece->SetLinearDamping(0.25f);
    Piece->SetAngularDamping(0.9f);
    Piece->SetGenerateOverlapEvents(false);
    Piece->SetNotifyRigidBodyCollision(true);
    Piece->OnComponentHit.AddUniqueDynamic(this, &UBBBMonsterGibPresentationSubsystem::OnPieceHit);
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->SetVisibility(false);
    Piece->RegisterComponentWithWorld(World);
    const int32 Slot = Pieces.Add(Piece);
    auto *Pose = NewObject<UPoseableMeshComponent>(PoolActor);
    PoolActor->AddInstanceComponent(Pose);
    Pose->PrimaryComponentTick.bCanEverTick = false;
    Pose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Pose->SetCanEverAffectNavigation(false);
    Pose->SetupAttachment(Piece);
    Pose->SetVisibility(false);
    Pose->RegisterComponentWithWorld(World);
    Poses.Add(Pose);
    BornAt.Add(-1.0f);
    StableSince.Add(-1.0f);
    SoundConfigs.Add(nullptr);
    PresentationConfigs.Add(nullptr);
    LandingPlayed.Add(false);
    if (PreparationSettings && PreparationSettings->Gore && PreparationSettings->Gore->Dismemberment
        && !PreparationSettings->Gore->Dismemberment->Parts.IsEmpty())
    {
        const auto &Parts = PreparationSettings->Gore->Dismemberment->Parts;
        const auto &Part = Parts[Slot % Parts.Num()];
        Piece->SetStaticMesh(Part.DetachedMesh);
        Pose->SetSkinnedAssetAndUpdate(Part.DetachedSkin);
        Piece->PrecachePSOs();
        Pose->PrecachePSOs();
    }
    return Slot;
}

int32 UBBBMonsterGibPresentationSubsystem::AcquireSlot(const UStaticMesh &Mesh)
{
    if (!GetWorld() || GetSimulatingCount() >= MaximumSimulating)
    {
        return INDEX_NONE;
    }
    // 池中有同一模型的空位时优先复用 找不到再看其他空位
    for (int32 Index = 0; Index < Pieces.Num(); ++Index)
    {
        if (BornAt[Index] < 0 && Pieces[Index]->GetStaticMesh() == &Mesh)
        {
            return Index;
        }
    }
    int32 Slot = BornAt.IndexOfByPredicate([](float Time) { return Time < 0; });
    // 总数到上限时尝试回收已经停下的部件 不抢正在模拟的对象
    if (Slot == INDEX_NONE && Pieces.Num() >= MaximumSimulating + MaximumSettled)
    {
        Slot = FindSettledRecycleSlot();
        if (Slot != INDEX_NONE)
        {
            ReleaseSlot(Slot);
        }
    }
    if (Slot == INDEX_NONE)
    {
        DesiredSlots = FMath::Max(DesiredSlots, FMath::Min(Pieces.Num() + 1, MaximumSimulating + MaximumSettled));
    }
    return Slot;
}

bool UBBBMonsterGibPresentationSubsystem::Emit(USkeletalMeshComponent& Source, UStaticMesh& Part,
    USkeletalMesh& PosePart, const FName Bone, const FVector& Direction, const FVector& Velocity,
    const uint32 Seed, const UBBBMonsterPresentationDefinition& Settings)
{
    UWorld* World = GetWorld();
    if (!World || !FApp::CanEverRender() || Direction.ContainsNaN() || Velocity.ContainsNaN() || Part.IsCompiling()
        || World->GetNetMode() == NM_DedicatedServer || (!Source.WasRecentlyRendered(0.2f) && World->WorldType != EWorldType::EditorPreview)
        || Source.GetPredictedLODLevel() > 2 || Source.bHiddenInGame || (Source.GetOwner() && Source.GetOwner()->IsHidden()))
    {
        return false;
    }
    const FTransform BoneWorld = Source.GetSocketTransform(Bone);
    if (BoneWorld.ContainsNaN() || Source.GetComponentTransform().ContainsNaN()
        || !Part.GetRenderData() || Part.GetRenderData()->Bounds.ContainsNaN() || PosePart.GetBounds().ContainsNaN())
    {
        UE_LOG(LogTemp, Error, TEXT("[BBBZombieGib]拒绝无效几何或变换 Part=%s Pose=%s Bone=%s Transform=%s"),
            *Part.GetPathName(), *PosePart.GetPathName(), *Bone.ToString(), *BoneWorld.ToString());
        return false;
    }
    const float DistanceSquared = ViewDistanceSquared(*World, BoneWorld.GetLocation());
    if (DistanceSquared > FMath::Square(2500.0f) || GetSimulatingCount() >= MaximumSimulating)
    {
        return false;
    }
    Prepare(Settings);
    const int32 Slot = AcquireSlot(Part);
    if (Slot == INDEX_NONE)
    {
        return false;
    }
    if (!ContactMaterial)
    {
        return false;
    }
    auto* Piece = Pieces[Slot].Get();
    auto* Pose = Poses[Slot].Get();
    Piece->EmptyOverrideMaterials();
    Piece->SetLinearDamping(0.25f);
    Piece->SetAngularDamping(0.9f);
    Piece->SetStaticMesh(&Part);
    Piece->SetPhysMaterialOverride(ContactMaterial);
    Piece->SetWorldTransform(BoneWorld, false, nullptr, ETeleportType::TeleportPhysics);
    const bool bCapturePose = DistanceSquared <= FMath::Square(1000.0f);
    Piece->SetVisibility(!bCapturePose);
    Pose->SetVisibility(bCapturePose);
    if (bCapturePose)
    {
        Pose->SetSkinnedAssetAndUpdate(&PosePart);
        Pose->SetRelativeTransform(Source.GetComponentTransform().GetRelativeTransform(BoneWorld));
        const auto& Captured = Source.GetComponentSpaceTransforms();
        const auto& Skeleton = PosePart.GetRefSkeleton();
        if (!ensureMsgf(Source.GetSkeletalMeshAsset()
            && BuildDetachedPose(Source.GetSkeletalMeshAsset()->GetRefSkeleton(), Captured, Skeleton, Pose->BoneSpaceTransforms),
            TEXT("[BBBZombieGib]最终姿态和部件骨骼不匹配 Bone=%s"), *Bone.ToString()))
        {
            ReleaseSlot(Slot);
            return false;
        }
        Pose->MarkRefreshTransformDirty();
        Pose->RefreshBoneTransforms();
    }
    for (int32 Index = 0; Index < 18; ++Index)
    {
        const float Value = Source.GetCustomPrimitiveData().Data.IsValidIndex(Index) ? Source.GetCustomPrimitiveData().Data[Index] : 0.0f;
        if (Index != 8 && Index != 9)
        {
            Piece->SetCustomPrimitiveDataFloat(Index, Value);
            Pose->SetCustomPrimitiveDataFloat(Index, Value);
        }
    }
    Piece->SetCustomPrimitiveDataFloat(8, 0.0f);
    Pose->SetCustomPrimitiveDataFloat(8, 0.0f);
    Piece->SetCustomPrimitiveDataFloat(9, 1.0f);
    Pose->SetCustomPrimitiveDataFloat(9, 1.0f);
    Piece->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
    Piece->SetUseCCD(true);
    Piece->SetSimulatePhysics(true);
    if (!Piece->IsSimulatingPhysics())
    {
        UE_LOG(LogTemp, Warning, TEXT("[BBBZombieGib]部件物理未就绪 不保留静止假残留 Mesh=%s"), *Part.GetPathName());
        ReleaseSlot(Slot);
        return false;
    }
    Piece->SetEnableGravity(true);
    const auto& Gibs = Settings.Gibs;
    const auto& PartSettings = Gibs.ReadPart(Bone);
    FRandomStream Random(Seed ^ GetTypeHash(Bone));
    const FVector Forward = Direction.GetSafeNormal(UE_SMALL_NUMBER, Source.GetForwardVector());
    const FVector Side = FVector::CrossProduct(Forward, FVector::UpVector).GetSafeNormal(UE_SMALL_NUMBER,
        BoneWorld.GetUnitAxis(EAxis::Y));
    Piece->SetMassOverrideInKg(NAME_None, PartSettings.Mass);
    Piece->SetPhysicsLinearVelocity((Velocity * Gibs.InheritedVelocityScale).GetClampedToMaxSize(Gibs.MaximumInheritedSpeed)
        + Forward * PartSettings.Speed * Random.FRandRange(Gibs.SpeedScale.X, Gibs.SpeedScale.Y) + FVector::UpVector * PartSettings.Lift
        + Side * Random.FRandRange(-Gibs.SideSpeed, Gibs.SideSpeed));
    const FVector Spin = (Side + Forward * Random.FRandRange(-Gibs.SpinDirectionSpread, Gibs.SpinDirectionSpread)).GetSafeNormal() * PartSettings.Spin;
    Piece->SetPhysicsAngularVelocityInDegrees(Spin);
    Piece->WakeAllRigidBodies();
    BornAt[Slot] = World->GetTimeSeconds();
    StableSince[Slot] = -1.0f;
    SoundConfigs[Slot] = Settings.Sounds;
    PresentationConfigs[Slot] = &Settings;
    LandingPlayed[Slot] = false;
    return true;
}

void UBBBMonsterGibPresentationSubsystem::OnPieceHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComponent, const FVector NormalImpulse, const FHitResult& Hit)
{
    const int32 Index = Pieces.IndexOfByPredicate([HitComponent](const auto& Piece)
    {
        return Piece.Get() == HitComponent;
    });
    if (Index == INDEX_NONE || BornAt[Index] < 0.0f || LandingPlayed[Index] || !Hit.bBlockingHit
        || Hit.ImpactNormal.Z < 0.35f || !OtherComponent)
    {
        return;
    }
    LandingPlayed[Index] = true;
    const auto* Audio = SoundConfigs[Index].Get();
    if (Audio && !Audio->Landings.IsEmpty())
    {
        UGameplayStatics::PlaySoundAtLocation(this, Audio->Landings[Index % Audio->Landings.Num()], Hit.ImpactPoint,
            0.35f, 0.9f, 0.0f, Audio->Attenuation, Audio->ContactConcurrency);
    }
}

void UBBBMonsterGibPresentationSubsystem::AdvancePresentation(const float Now)
{
    if (!FMath::IsFinite(Now) || Now <= AdvancedTime)
    {
        return;
    }
    AdvancedTime = Now;
    if (DesiredSlots > 0 && GetWorld()->GetNetMode() != NM_DedicatedServer)
    {
        if (Pieces.Num() < DesiredSlots)
        {
            CreateSlot();
        }
    }
    int32 Settled = GetSettledCount();
    for (int32 Index = 0; Index < Pieces.Num(); ++Index)
    {
        if (BornAt[Index] < 0.0f)
        {
            continue;
        }
        auto* Piece = Pieces[Index].Get();
        const float Age = Now - BornAt[Index];
        const auto& Settings = PresentationConfigs[Index]->Gibs;
        if (Poses[Index] && Poses[Index]->IsVisible() && ViewDistanceSquared(*GetWorld(), Piece->GetComponentLocation()) > FMath::Square(1400.0f))
        {
            Poses[Index]->SetVisibility(false);
            Piece->SetVisibility(true);
        }
        const bool bVisible = Piece->WasRecentlyRendered(0.2f) || (Poses[Index] && Poses[Index]->WasRecentlyRendered(0.2f));
        const float Fade = FMath::Clamp((Age - Settings.Lifetime) / Settings.FadeDuration, 0.0f, 1.0f);
        if (!FMath::IsNearlyEqual(Piece->GetCustomPrimitiveData().Data.IsValidIndex(8)
            ? Piece->GetCustomPrimitiveData().Data[8] : 0.0f, Fade))
        {
            Piece->SetCustomPrimitiveDataFloat(8, Fade);
            if (Poses[Index])
            {
                Poses[Index]->SetCustomPrimitiveDataFloat(8, Fade);
            }
        }
        if (Age >= Settings.Lifetime && (!bVisible || Age >= Settings.Lifetime + Settings.FadeDuration))
        {
            Settled -= Piece->IsSimulatingPhysics() ? 0 : 1;
            ReleaseSlot(Index);
            continue;
        }
        if (!Piece->IsSimulatingPhysics())
        {
            continue;
        }
        const bool bStable = Piece->GetPhysicsLinearVelocity().SizeSquared() < FMath::Square(Settings.RestLinearSpeed)
            && Piece->GetPhysicsAngularVelocityInDegrees().SizeSquared() < FMath::Square(Settings.RestAngularSpeed);
        if (!bStable)
        {
            StableSince[Index] = -1.0f;
        }
        if (bStable && StableSince[Index] < 0.0f)
        {
            StableSince[Index] = Now;
        }
        if (Age > 8.0f && !bVisible)
        {
            ReleaseSlot(Index);
            continue;
        }
        if (StableSince[Index] >= 0.0f && Now - StableSince[Index] > Settings.RestDuration && Age > 1.0f)
        {
            FHitResult Support;
            const FVector Origin = Piece->Bounds.Origin;
            const float Depth = Piece->Bounds.BoxExtent.Z + 3.0f;
            FCollisionQueryParams Query(SCENE_QUERY_STAT(BBBZombieGibSupport));
            Query.AddIgnoredComponent(Piece);
            FCollisionObjectQueryParams Objects;
            Objects.AddObjectTypesToQuery(ECC_WorldStatic);
            Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
            const bool bSupported = GetWorld()->LineTraceSingleByObjectType(Support, Origin,
                Origin - FVector::UpVector * Depth, Objects, Query) && Support.ImpactNormal.Z >= 0.35f;
            if (!bSupported)
            {
                StableSince[Index] = -1.0f;
                Piece->WakeAllRigidBodies();
                continue;
            }
            Piece->PutAllRigidBodiesToSleep();
            Piece->SetSimulatePhysics(false);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            ++Settled;
            if (Settled > MaximumSettled)
            {
                const int32 Oldest = FindSettledRecycleSlot();
                if (Oldest != INDEX_NONE)
                {
                    ReleaseSlot(Oldest);
                    --Settled;
                }
            }
        }
    }
}

void UBBBMonsterGibPresentationSubsystem::OnPoolDestroyed(AActor*)
{
    // 原生回放跳转会销毁本地临时载体 子系统仍属于同一个世界
    Poses.Reset();
    Pieces.Reset();
    BornAt.Reset();
    StableSince.Reset();
    SoundConfigs.Reset();
    PresentationConfigs.Reset();
    LandingPlayed.Reset();
    AdvancedTime = -1.0f;
}

void UBBBMonsterGibPresentationSubsystem::Deinitialize()
{
    AActor* PoolActor = Pieces.IsEmpty() || !IsValid(Pieces[0]) ? nullptr : Pieces[0]->GetOwner();
    for (UPoseableMeshComponent* Pose : Poses)
    {
        if (IsValid(Pose))
        {
            Pose->DestroyComponent();
        }
    }
    for (UStaticMeshComponent* Piece : Pieces)
    {
        if (IsValid(Piece))
        {
            Piece->DestroyComponent();
        }
    }
    Poses.Reset();
    Pieces.Reset();
    BornAt.Reset();
    StableSince.Reset();
    SoundConfigs.Reset();
    PresentationConfigs.Reset();
    LandingPlayed.Reset();
    ContactMaterial = nullptr;
    if (IsValid(PoolActor))
    {
        PoolActor->OnDestroyed.RemoveDynamic(this, &UBBBMonsterGibPresentationSubsystem::OnPoolDestroyed);
        PoolActor->Destroy();
    }
    PreparationSettings = nullptr;
    DesiredSlots = 0;
    Super::Deinitialize();
}
