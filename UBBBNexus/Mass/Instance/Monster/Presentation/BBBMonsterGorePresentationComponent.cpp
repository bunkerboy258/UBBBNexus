#include "BBBMonsterGorePresentationComponent.h"
#include "BBBMonsterBloodPresentationSubsystem.h"
#include "BBBMonsterGibPresentationSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterGoreDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterGoreFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/HitReaction/BBBMonsterHitReactionFragment.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "PSOPrecache.h"

namespace
{
    FVector CurrentContact(const UBBBMonsterGoreDefinition& Definition,
        const FBBBMonsterDismembermentPartDefinition& Part, const USkeletalMeshComponent& Body)
    {
        const auto& Skeleton = Definition.Body->GetRefSkeleton();
        const int32 Bone = Skeleton.FindBoneIndex(Part.Bone);
        if (Bone == INDEX_NONE || Body.GetBoneIndex(Part.Bone) == INDEX_NONE)
        {
            return Body.GetComponentTransform().TransformPosition(Part.Contact);
        }
        FTransform Reference = Skeleton.GetRefBonePose()[Bone];
        for (int32 Parent = Skeleton.GetParentIndex(Bone); Parent != INDEX_NONE; Parent = Skeleton.GetParentIndex(Parent))
        {
            Reference *= Skeleton.GetRefBonePose()[Parent];
        }
        return Body.GetSocketTransform(Part.Bone).TransformPosition(Reference.InverseTransformPosition(Part.Contact));
    }

    void Write(USkeletalMeshComponent& Mesh, const int32 Index, const float Value)
    {
        const auto& Data = Mesh.GetCustomPrimitiveData().Data;
        if (!FMath::IsNearlyEqual(Data.IsValidIndex(Index) ? Data[Index] : 0.0f, Value))
        {
            Mesh.SetCustomPrimitiveDataFloat(Index, Value);
        }
    }
}

UBBBMonsterGorePresentationComponent::UBBBMonsterGorePresentationComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UBBBMonsterGorePresentationComponent::Prepare(const UBBBMonsterGoreDefinition& Definition)
{
    if (!Body)
    {
        Body = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
    }
    if (!Body)
    {
        return false;
    }
    if (AppliedDefinition == &Definition && Body->GetSkeletalMeshAsset() == Definition.Body)
    {
        return true;
    }
    if (!Definition.IsReady())
    {
        return false;
    }
    ResetPresentation();
    Body->SetSkeletalMesh(Definition.Body);
    Body->EmptyOverrideMaterials();
    // 第一次接管身体时记下原材质 这个模型交给下一只小怪之前还要还原
    for (int32 Index = 0; Index < Definition.Materials.Num(); ++Index)
    {
        OriginalMaterials.Add(Body->GetMaterial(Index));
    }
    AppliedDefinition = &Definition;
    return true;
}

bool UBBBMonsterGorePresentationComponent::PrepareNext(const UBBBMonsterGoreDefinition &Definition,
    const FBBBMonsterGoreFragment &Facts, const bool bOnlyRequired)
{
    bool bOpenTorso = false;
    bool bHasRequired = false;
    for (int32 Index = 0; Index < 5; ++Index)
    {
        bHasRequired |= Facts.DismembermentPresets[Index] != 0 && !Tissue[Index];
    }
    for (int32 Index = 0; Index < 8; ++Index)
    {
        bOpenTorso |= Definition.Destruction && Facts.DestructionStrengths[Index] / 255.0f >= Definition.Destruction->OpeningThreshold;
    }
    bHasRequired |= bOpenTorso && !Tissue[5];
    if (bOnlyRequired && !bHasRequired)
    {
        return false;
    }
    if (!Prepare(Definition))
    {
        return false;
    }
    if (!bDamagePSORequested)
    {
#if UE_WITH_PSO_PRECACHING
        FPSOPrecacheParams Params;
        Body->SetupPrecachePSOParams(Params);
        FMaterialInterfacePSOPrecacheParamsList Entries;
        Body->CollectPSOPrecacheData(Params, Entries);
        for (int32 Index = 0; Index < Definition.Materials.Num(); ++Index)
        {
            auto *Material = Definition.Materials[Index].Get();
            if (!Material)
            {
                continue;
            }
            for (const auto &Entry : Entries)
            {
                if ((OriginalMaterials.IsValidIndex(Index) && Entry.MaterialInterface == OriginalMaterials[Index])
                    || Entry.MaterialInterface == Material)
                {
                    TArray<FMaterialPSOPrecacheRequestID> Requests;
                    Material->PrecachePSOs(Entry.VertexFactoryDataList, Entry.PSOPrecacheParams,
                        EPSOPrecachePriority::Medium, Requests);
                }
            }
        }
#endif
        bDamagePSORequested = true;
        // 预先准备时分帧创建 已经需要显示的部件在这次调用里继续准备
        if (!bOnlyRequired)
        {
            return true;
        }
    }
    const EBBBMonsterHitRegion Regions[] = {EBBBMonsterHitRegion::Head, EBBBMonsterHitRegion::LeftArm,
        EBBBMonsterHitRegion::RightArm, EBBBMonsterHitRegion::LeftLeg, EBBBMonsterHitRegion::RightLeg};
    for (int32 Index = 0; Index < 6; ++Index)
    {
        if (Tissue[Index])
        {
            continue;
        }
        const bool bRequired = Index < 5 ? Facts.DismembermentPresets[Index] != 0 : bOpenTorso;
        if (bOnlyRequired && !bRequired)
        {
            continue;
        }
        USkeletalMesh *Resource = Definition.Destruction->Interior;
        if (Index < 5)
        {
            const auto *Part = bRequired ? Definition.Dismemberment->Find(Facts.DismembermentPresets[Index])
                : Definition.Dismemberment->Parts.FindByPredicate([&](const auto &Value)
                    { return Value.Region == Regions[Index] && Value.Tissue; });
            Resource = Part ? Part->Tissue.Get() : nullptr;
        }
        if (!Resource)
        {
            continue;
        }
        auto *Component = NewObject<USkeletalMeshComponent>(GetOwner());
        Component->PrimaryComponentTick.bCanEverTick = false;
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetCanEverAffectNavigation(false);
        Component->SetReceivesDecals(false);
        Component->SetCastShadow(false);
        Component->SetVisibleInRayTracing(false);
        Component->bAffectDynamicIndirectLighting = false;
        Component->bAffectDistanceFieldLighting = false;
        Component->SetAllowAnimCurveEvaluation(false);
        Component->SetDisablePostProcessBlueprint(true);
        Component->bUseAttachParentBound = true;
        Component->SetupAttachment(Body);
        Component->SetSkeletalMesh(Resource);
        Component->SetLeaderPoseComponent(Body, true);
        Component->SetVisibility(false);
        Component->RegisterComponent();
        Component->SetComponentTickEnabled(false);
        Component->PrecachePSOs();
        Tissue[Index] = Component;
        bNeedsGoreRefresh = true;
        return true;
    }
    return false;
}

void UBBBMonsterGorePresentationComponent::Apply(const UBBBMonsterGoreDefinition& Definition,
    const FBBBMonsterGoreFragment& Facts, const FBBBMonsterHitReactionFragment& Hit,
    const FVector& Velocity, const uint32 Seed, const bool bRestore, const bool bForceCloseDetail)
{
    if (!Prepare(Definition))
    {
        return;
    }
    const bool bEditorPreview = GetWorld()->WorldType == EWorldType::EditorPreview;
    if (bEditorPreview)
    {
        while (PrepareNext(Definition, Facts, false))
        {
        }
    }
    else if (bForceCloseDetail)
    {
        // 近处和预览时及时补全已经需要显示的部件
        while (PrepareNext(Definition, Facts, true))
        {
        }
    }

    const int32 BodyPredictedLOD = Body->GetPredictedLODLevel();
    const auto& BodyData = Body->GetCustomPrimitiveData().Data;
    const float CurrentFirstDestructionStrength = BodyData.IsValidIndex(10) ? BodyData[10] : 0.0f;

    // 强化表现也写入身体参数 10 保留每帧覆盖后的原有刷新顺序
    if (!bEditorPreview && !bNeedsGoreRefresh && !bRestore && AppliedBodyLOD == BodyPredictedLOD
        && bAppliedCloseDetail == bForceCloseDetail
        && FMemory::Memcmp(AppliedPresets, Facts.DismembermentPresets, sizeof(AppliedPresets)) == 0
        && FMemory::Memcmp(AppliedDestructionStrengths, Facts.DestructionStrengths, sizeof(AppliedDestructionStrengths)) == 0
        && FMath::IsNearlyEqual(CurrentFirstDestructionStrength, Facts.DestructionStrengths[0] / 255.0f))
    {
        return;
    }

    bool bDamaged = false;
    bool bOpenTorso = false;
    bool bNewTorsoOpening = false;
    for (int32 Index = 0; Index < 5; ++Index)
    {
        bDamaged |= Facts.DismembermentPresets[Index] != 0;
        Write(*Body, 1 + Index, Facts.DismembermentPresets[Index]);
    }
    for (int32 Index = 0; Index < 8; ++Index)
    {
        const float Strength = Facts.DestructionStrengths[Index] / 255.0f;
        const auto& Data = Body->GetCustomPrimitiveData().Data;
        const float Previous = Data.IsValidIndex(10 + Index) ? Data[10 + Index] : 0.0f;
        bNewTorsoOpening |= Previous < Definition.Destruction->OpeningThreshold
            && Strength >= Definition.Destruction->OpeningThreshold;
        bDamaged |= Strength > 0;
        bOpenTorso |= Strength >= Definition.Destruction->OpeningThreshold;
        Write(*Body, 10 + Index, Strength);
    }
    if (bUsingDamageMaterials != bDamaged)
    {
        for (int32 Index = 0; Index < Definition.Materials.Num(); ++Index)
        {
            Body->SetMaterial(Index, bDamaged ? Definition.Materials[Index] : OriginalMaterials[Index]);
        }
        bUsingDamageMaterials = bDamaged;
    }
    TArray<FBBBMonsterBloodImpact, TInlineAllocator<5>> Bursts;
    if (bNewTorsoOpening && !bRestore && Hit.Serial != 0 && Hit.Age >= 0.0f && Hit.Age <= 0.25f
        && Hit.Region == EBBBMonsterHitRegion::Torso)
    {
        FBBBMonsterBloodImpact Burst;
        Burst.Position = Hit.Position;
        Burst.Direction = Hit.Direction;
        Burst.Normal = Hit.Normal;
        Burst.Region = Hit.Region;
        Burst.Seed = Seed ^ Hit.Serial;
        Burst.bWoundOpening = true;
        Burst.Source = ResidueSource;
        Bursts.Add(Burst);
    }
    for (int32 Index = 0; Index < 6; ++Index)
    {
        const auto* Part = Index < 5 ? Definition.Dismemberment->Find(Facts.DismembermentPresets[Index]) : nullptr;
        USkeletalMesh* Resource = Part ? Part->Tissue.Get() : nullptr;
        if (Index == 5 && bOpenTorso)
        {
            Resource = Definition.Destruction->Interior;
        }
        const bool bVisible = Resource && (bForceCloseDetail || BodyPredictedLOD <= 2);
        if (Tissue[Index])
        {
            bool bNeedSyncPose = false;
            if (bVisible && Tissue[Index]->GetSkeletalMeshAsset() != Resource)
            {
                Tissue[Index]->SetSkeletalMesh(Resource);
                bNeedSyncPose = true;
            }
            if (bVisible && (bNeedSyncPose || Tissue[Index]->LeaderPoseComponent.Get() != Body))
            {
                Tissue[Index]->SetLeaderPoseComponent(Body, true);
                bNeedSyncPose = true;
            }
            if (bVisible)
            {
                const int32 TargetLod = bForceCloseDetail && BodyPredictedLOD > 2
                    ? 1
                    : FMath::Clamp(BodyPredictedLOD + 1, 1, Resource->GetLODNum());
                Tissue[Index]->SetForcedLOD(TargetLod);
            }
            const auto& Data = Body->GetCustomPrimitiveData().Data;
            for (int32 Parameter = 1; Parameter < 18; ++Parameter)
            {
                Write(*Tissue[Index], Parameter, Data.IsValidIndex(Parameter) ? Data[Parameter] : 0);
            }
            const bool bWasVisible = Tissue[Index]->IsVisible();
            if (bWasVisible != bVisible)
            {
                Tissue[Index]->SetVisibility(bVisible);
                if (bVisible)
                {
                    Tissue[Index]->SetLeaderPoseComponent(Body, true);
                    bNeedSyncPose = true;
                }
            }
            if (bVisible && bNeedSyncPose)
            {
                Tissue[Index]->MarkRenderDynamicDataDirty();
            }
        }
        if (Part && AppliedPresets[Index] != Part->Id)
        {
            const auto* Previous = Definition.Dismemberment->Find(AppliedPresets[Index]);
            auto* DetachedSkin = Previous ? Part->RemainingSkin.Get() : Part->DetachedSkin.Get();
            auto* DetachedMesh = Previous ? Part->RemainingMesh.Get() : Part->DetachedMesh.Get();
            if (!bRestore && Hit.Serial != 0 && Hit.Age >= 0.0f && Hit.Age <= 0.25f)
            {
                if (auto* Pieces = GetWorld()->GetSubsystem<UBBBMonsterGibPresentationSubsystem>(); Pieces && DetachedSkin && DetachedMesh)
                {
                    FVector InheritedVelocity = Velocity;
                    if (Body->IsSimulatingPhysics())
                    {
                        InheritedVelocity = Body->GetPhysicsLinearVelocity(Part->Bone);
                    }
                    Pieces->Emit(*Body, *DetachedMesh, *DetachedSkin, Part->Bone,
                        Hit.Direction, InheritedVelocity, Seed ^ Hit.Serial, *Definition.GetTypedOuter<UBBBMonsterPresentationDefinition>());
                }
                FBBBMonsterBloodImpact Burst;
                Burst.Position = CurrentContact(Definition, *Part, *Body);
                Burst.Direction = Hit.Direction;
                Burst.Normal = Hit.Normal;
                Burst.Region = Part->Region;
                Burst.Seed = Seed ^ Hit.Serial ^ Index * 7919u;
                Burst.bSevering = true;
                Burst.Source = ResidueSource;
                Bursts.Add(Burst);
            }
            if (Part->DetachedSkin && Body->IsPhysicsStateCreated() && Body->bHasValidBodies)
            {
                Body->SetAllBodiesBelowPhysicsDisabled(Part->Bone, true);
            }
        }
        if (Index < 5)
        {
            AppliedPresets[Index] = Part ? static_cast<uint8>(Part->Id) : 0;
        }
    }
    if (!Bursts.IsEmpty())
    {
        if (auto* Blood = GetWorld()->GetSubsystem<UBBBMonsterBloodPresentationSubsystem>())
        {
            Blood->Publish(*Definition.GetBlood(), Bursts);
        }
    }
    FMemory::Memcpy(AppliedDestructionStrengths, Facts.DestructionStrengths, sizeof(AppliedDestructionStrengths));
    AppliedBodyLOD = BodyPredictedLOD;
    bAppliedCloseDetail = bForceCloseDetail;
    bNeedsGoreRefresh = false;
}

void UBBBMonsterGorePresentationComponent::ResetPresentation()
{
    if (Body)
    {
        if (AppliedDefinition && AppliedDefinition->Dismemberment)
        {
            for (const auto& Part : AppliedDefinition->Dismemberment->Parts)
            {
                if (Body->IsPhysicsStateCreated() && Body->bHasValidBodies)
                {
                    Body->SetAllBodiesBelowPhysicsDisabled(Part.Bone, false);
                }
            }
        }
        for (int32 Index = 0; Index < OriginalMaterials.Num(); ++Index)
        {
            Body->SetMaterial(Index, OriginalMaterials[Index]);
        }
        for (int32 Index = 1; Index < 18; ++Index)
        {
            Write(*Body, Index, 0);
        }
    }
    for (auto& Component : Tissue)
    {
        if (Component)
        {
            Component->SetVisibility(false);
        }
    }
    OriginalMaterials.Reset();
    AppliedDefinition = nullptr;
    FMemory::Memzero(AppliedPresets);
    bNeedsGoreRefresh = true;
    bUsingDamageMaterials = false;
    bDamagePSORequested = false;
}

void UBBBMonsterGorePresentationComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    ResetPresentation();
    for (auto& Component : Tissue)
    {
        if (Component)
        {
            Component->DestroyComponent();
            Component = nullptr;
        }
    }
    Body = nullptr;
    Super::EndPlay(EndPlayReason);
}
