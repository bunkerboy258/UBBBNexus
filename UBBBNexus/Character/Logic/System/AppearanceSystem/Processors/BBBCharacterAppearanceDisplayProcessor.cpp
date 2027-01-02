#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/Processors/BBBCharacterAppearanceDisplayProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/DomainData/Context/BBBCharacterAppearanceUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Wearable/Catalog/BBBWearableCatalog.h"
#include "Components/SkeletalMeshComponent.h"

namespace
{
    bool OccludesEyes(const FName Name)
    {
        return Name == TEXT("Part_Head") || Name == TEXT("Part_Hair") || Name == TEXT("Part_Beard")
            || Name == TEXT("Part_Headgear") || Name == TEXT("Part_Face");
    }
}

void FBBBCharacterAppearanceDisplayProcessor::Update(FBBBCharacterAppearanceUpdateContext &Context) const
{
    const auto &Fact = Context.Data.Appearance.ReadCharacterAppearanceSelectionState().Snapshot;
    auto &Display = Context.Data.Appearance.DisplayState;
    const bool bHide = Context.Data.Camera.ReadCharacterViewState().Mode == EBBBCharacterCameraMode::FirstPerson;
    if (Display.bHeadHidden != bHide)
    {
        // 切换观察方式时只更新遮挡眼睛的部件 保持穿戴结果和资源请求不变
        TInlineComponentArray<USkeletalMeshComponent *> Parts(&Context.Character);
        for (auto *Part : Parts)
        {
            if (OccludesEyes(Part->GetFName()))
            {
                Part->SetCastHiddenShadow(bHide);
                Part->SetHiddenInGame(bHide || !Part->GetSkeletalMeshAsset());
            }
        }
        Display.bHeadHidden = bHide;
    }
    const float Now = Context.Data.External.ReadWorldState().WorldTimeSeconds;
    if (Context.Character.GetNetMode() == NM_DedicatedServer || !Fact.IsValid() || Context.bWaitingForResources
        || (Display.PreparedRevision == Fact.Revision && (Display.bApplied || Now < Display.RetryAfterTime)))
    {
        return;
    }
    auto *Leader = Context.Character.GetMesh();
    const auto &Base = Context.Config;
    const auto &Slots = FBBBCharacterItemConfig::WearSlots;
    TArray<FName> Names = Slots;
    Names.Append({TEXT("Head"), TEXT("Hair"), TEXT("Beard")});
    TArray<USkeletalMesh *> Default = {nullptr, nullptr, Base.Upper, nullptr, nullptr, nullptr, Base.Lower,
        Base.Hands, Base.Head, Base.Hair, Base.Beard};
    TArray<USkeletalMesh *> Meshes = Default;
    Meshes[9] = Fact.bShowHair ? Base.Hair.Get() : nullptr;
    Meshes[10] = Fact.bShowBeard ? Base.Beard.Get() : nullptr;
    TInlineComponentArray<USkeletalMeshComponent *> Components(&Context.Character);
    TArray<USkeletalMeshComponent *> Targets;
    bool bReady = Leader && Leader->GetSkeletalMeshAsset() && Base.Head && Base.Upper && Base.Hands && Base.Lower;
    for (int32 I = 0; I < Names.Num(); ++I)
    {
        const FName Name(*FString::Printf(TEXT("Part_%s"), *Names[I].ToString()));
        auto **Found = Components.FindByPredicate([Name](const auto *Part) { return Part->GetFName() == Name; });
        Targets.Add(Found ? *Found : nullptr);
        bReady &= Found && *Found != Leader;
        if (Fact.Parts.IsValidIndex(I) && !Fact.Parts[I].IsNone())
        {
            const auto *Entry = Context.Catalog ? Context.Catalog->FindItem(Fact.Parts[I]) : nullptr;
            if (!Entry || Entry->Definition->WearSlot != Names[I])
            {
                bReady = false;
                continue;
            }
            const auto &Unit = Entry->Appearance;
            Meshes[I] = Base.bDarkSkin && !Unit.DarkMesh.IsNull() ? Unit.DarkMesh.Get() : Unit.Mesh.Get();
            bReady &= Meshes[I] != nullptr;
        }
        if (bReady && Meshes[I] && Meshes[I]->GetSkeleton() != Leader->GetSkeletalMeshAsset()->GetSkeleton())
        {
            bReady = false;
        }
    }
    if (!bReady && Display.PreparedRevision != Fact.Revision)
    {
        UE_LOG(LogTemp, Warning, TEXT("穿戴网格或组件无效 %s 版本 %llu"), *Context.Character.GetName(), Fact.Revision);
    }
    if (Leader)
    {
        Leader->SetHiddenInGame(true);
        Leader->SetVisibility(false);
        Leader->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        for (int32 I = 0; I < Targets.Num(); ++I)
        {
            auto *Part = Targets[I];
            if (!Part || Part == Leader)
            {
                continue;
            }
            auto *Mesh = bReady ? Meshes[I] : Default[I];
            if (Part->GetSkeletalMeshAsset() != Mesh || Part->LeaderPoseComponent.Get() != (Mesh ? Leader : nullptr))
            {
                Part->SetLeaderPoseComponent(nullptr);
                Part->EmptyOverrideMaterials();
                Part->SetSkeletalMesh(Mesh);
                Part->bSyncAttachParentLOD = false;
                Part->bIgnoreLeaderPoseComponentLOD = true;
                Part->SetLeaderPoseComponent(Mesh ? Leader : nullptr);
            }
            const bool bOccludes = OccludesEyes(Part->GetFName());
            Part->SetCastHiddenShadow(bOccludes && bHide);
            Part->SetHiddenInGame(!Mesh || (bOccludes && bHide));
            Part->SetVisibility(Mesh != nullptr);
        }
    }
    Display.PreparedRevision = Fact.Revision;
    Display.bApplied = bReady;
    Display.RetryAfterTime = bReady ? 0 : Now + 1;
    if (bReady)
    {
        Display.AppliedRevision = Fact.Revision;
    }
}

void FBBBCharacterAppearanceDisplayProcessor::Shutdown(FBBBCharacterAppearanceUpdateContext &Context)
{
    Context.Data.Appearance.DisplayState = {};
    Context.Data.Appearance.InputState = {};
    Context.Data.Appearance.SelectionState = {};
}
