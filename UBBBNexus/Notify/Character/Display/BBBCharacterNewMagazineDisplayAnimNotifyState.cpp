#include "BBBWork/UBBBNexus/Notify/Character/Display/BBBCharacterNewMagazineDisplayAnimNotifyState.h"

#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

namespace
{
    const FName NewMagazineTag(TEXT("BBB_CharacterNewHandMagazine"));

    UStaticMeshComponent *FindNewMagazine(USkeletalMeshComponent &HandMesh, const bool bActiveOnly)
    {
        TArray<USceneComponent *> Children;
        HandMesh.GetChildrenComponents(false, Children);

        for (USceneComponent *Child : Children)
        {
            UStaticMeshComponent *Magazine = Cast<UStaticMeshComponent>(Child);
            if (Magazine && Magazine->ComponentHasTag(NewMagazineTag) && (!bActiveOnly || Magazine->IsVisible()))
            {
                return Magazine;
            }
        }

        return nullptr;
    }
}

void UBBBCharacterNewMagazineDisplayAnimNotifyState::NotifyBegin(
    USkeletalMeshComponent *MeshComp,
    UAnimSequenceBase *,
    float,
    const FAnimNotifyEventReference &)
{
    ABBBCharacter *Character = MeshComp ? Cast<ABBBCharacter>(MeshComp->GetOwner()) : nullptr;
    if (!Character || Character->GetNetMode() == NM_DedicatedServer)
    {
        return;
    }

    if (!ensureMsgf(IsInGameThread() && MagazineMesh
        && MeshComp->GetBoneIndex(HandBoneName) != INDEX_NONE
        && !HandMagazineTransform.ContainsNaN()
        && !FindNewMagazine(*MeshComp, true),
        TEXT("新弹匣角色表现缺少网格 骨骼 位置或存在重复组件 %s"), *Character->GetName()))
    {
        return;
    }

    // 新弹匣仅是角色动画的临时视觉对象 不读取装备也不改变装填状态
    FName MagazineName = NAME_None;
    EObjectFlags MagazineFlags = RF_Transient;

#if WITH_EDITOR
    // 编辑器中的临时实例使用可辨认的名称和事务标记 便于选中后调整手部相对变换
    MagazineName = MakeUniqueObjectName(Character, UStaticMeshComponent::StaticClass(), TEXT("BBB_NewHandMagazine"));
    MagazineFlags |= RF_Transactional;
#endif

    UStaticMeshComponent *Magazine = FindNewMagazine(*MeshComp, false);
    if (!Magazine)
    {
        Magazine = NewObject<UStaticMeshComponent>(Character, MagazineName, MagazineFlags);
    }
    if (!ensureMsgf(Magazine, TEXT("新弹匣角色表现创建组件失败 %s"), *Character->GetName()))
    {
        return;
    }

    Magazine->ComponentTags.Add(NewMagazineTag);
    Magazine->SetCanEverAffectNavigation(false);
    Magazine->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Magazine->SetGenerateOverlapEvents(false);
    Magazine->SetMobility(EComponentMobility::Movable);
    Magazine->SetStaticMesh(MagazineMesh);

#if WITH_EDITOR
    // 实例组件注册使详情面板开放变换编辑 销毁时引擎同步移除实例列表 不写回通知资产
    Character->AddInstanceComponent(Magazine);
    Magazine->bSelectable = true;
    Magazine->bWantsEditorEffects = true;
#endif

    if (!Magazine->IsRegistered())
    {
        Magazine->RegisterComponent();
    }
    Magazine->SetVisibility(true);
    if (!ensureMsgf(Magazine->IsRegistered()
        && Magazine->AttachToComponent(MeshComp, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HandBoneName),
        TEXT("新弹匣角色表现注册或手部附着失败 %s"), *Character->GetName()))
    {
        Magazine->SetVisibility(false);
        Magazine->SetComponentTickEnabled(false);
        return;
    }

    Magazine->SetRelativeTransform(HandMagazineTransform);

    UE_LOG(LogTemp, Log, TEXT("[BBBRifleMagazine] New magazine spawned on character hand Character=%s"), *Character->GetName());
}

void UBBBCharacterNewMagazineDisplayAnimNotifyState::NotifyEnd(
    USkeletalMeshComponent *MeshComp,
    UAnimSequenceBase *,
    const FAnimNotifyEventReference &)
{
    if (!MeshComp)
    {
        return;
    }

    UStaticMeshComponent *Magazine = FindNewMagazine(*MeshComp, true);
    if (!Magazine)
    {
        return;
    }

    Magazine->SetVisibility(false);
    Magazine->SetComponentTickEnabled(false);
    UE_LOG(LogTemp, Log, TEXT("[BBBRifleMagazine] New magazine display ended Mesh=%s"), *MeshComp->GetName());
}
