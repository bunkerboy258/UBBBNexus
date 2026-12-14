#include "BBBWork/UBBBNexus/Notify/Character/Display/BBBCharacterHeldObjectDisplayAnimNotifyState.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"

void UBBBCharacterHeldObjectDisplayAnimNotifyState::NotifyBegin(
    USkeletalMeshComponent *MeshComp,
    UAnimSequenceBase *,
    float,
    const FAnimNotifyEventReference &)
{
    if (!MeshComp || !MeshComp->GetOwner() || MeshComp->GetOwner()->GetNetMode() == NM_DedicatedServer || !ObjectMesh
        || MeshComp->GetBoneIndex(HandBoneName) == INDEX_NONE || HandObjectTransform.ContainsNaN())
    {
        return;
    }

    const FName DisplayTag(*GetPathName());
    TArray<USceneComponent *> Children;
    MeshComp->GetChildrenComponents(false, Children);

    for (USceneComponent *Child : Children)
    {
        if (Child && Child->ComponentHasTag(DisplayTag))
        {
            return;
        }
    }

    UStaticMeshComponent *Display = NewObject<UStaticMeshComponent>(MeshComp->GetOwner(), NAME_None, RF_Transient);
    Display->ComponentTags.Add(DisplayTag);
    // 必须在 SetStaticMesh 与 RegisterComponent 之前关闭导航影响与碰撞，防止霰弹装弹手部弹丸触发动态 NavMesh 重建导致周边僵尸顿住
    Display->SetCanEverAffectNavigation(false);
    Display->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Display->SetGenerateOverlapEvents(false);
    Display->SetMobility(EComponentMobility::Movable);
    Display->SetCastShadow(false);
    Display->SetVisibleInRayTracing(false);
    Display->bAffectDynamicIndirectLighting = false;
    Display->bAffectDistanceFieldLighting = false;
    Display->SetStaticMesh(ObjectMesh);
    Display->RegisterComponent();

    if (!Display->IsRegistered()
        || !Display->AttachToComponent(MeshComp, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HandBoneName))
    {
        Display->DestroyComponent();
        return;
    }

    Display->SetRelativeTransform(HandObjectTransform);
}

void UBBBCharacterHeldObjectDisplayAnimNotifyState::NotifyEnd(
    USkeletalMeshComponent *MeshComp,
    UAnimSequenceBase *,
    const FAnimNotifyEventReference &)
{
    if (!MeshComp)
    {
        return;
    }

    const FName DisplayTag(*GetPathName());
    TArray<USceneComponent *> Children;
    MeshComp->GetChildrenComponents(false, Children);

    for (USceneComponent *Child : Children)
    {
        if (Child && Child->ComponentHasTag(DisplayTag))
        {
            Child->DestroyComponent();
        }
    }
}
