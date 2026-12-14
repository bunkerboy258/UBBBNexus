#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterInteractionLifecycleProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/Context/BBBCharacterInteractionUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Logic/Core/Update/BBBCharacterUpdatePipeline.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/AuthorityFact/Equipment/FBBBEquipmentEquipAuthorityFactPacket.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void FBBBCharacterInteractionLifecycleProcessor::Update(FBBBCharacterInteractionUpdateContext &Context) const
{
    if (!Context.bHasSelectionResult)
    {
        return;
    }

    if (Context.bIsMirror)
    {
        UpdateMirror(Context);
        return;
    }

    UpdateLocal(Context);
}

void FBBBCharacterInteractionLifecycleProcessor::UpdateLocal(FBBBCharacterInteractionUpdateContext &Context)
{
    auto &Selection = Context.RuntimeData.Interaction.InteractionSelectionState;
    AActor *Desired = IsValid(Context.DesiredItem) ? Context.DesiredItem : nullptr;

    // 手里拿的装备没变就跳过
    if (Selection.ActiveMainHandInstance == Desired)
    {
        return;
    }

    // 卸下旧装备但不销毁 它仍留在背包里保留弹匣等状态
    if (AActor *Previous = Selection.ActiveMainHandInstance)
    {
        Detach(Context.CharacterMesh, *Previous);
    }

    Selection.ActiveMainHandInstance = nullptr;
    Selection.ActiveItemId = NAME_None;
    ++Selection.ActiveGeneration;

    // 切到空手时卸完旧装备即可结束
    if (!Desired)
    {
        return;
    }

    // 把背包里现成的装备挂到右手
    if (!ensureMsgf(Attach(Context.CharacterMesh, Context.RightHandSocketName, *Desired), TEXT("主手挂接失败 %s"), *GetNameSafe(Desired)))
    {
        return;
    }

    Selection.ActiveMainHandInstance = Desired;

    // 挂接成功后通知装备播放掏枪动作
    if (auto *Equipment = Cast<ABBBEquipment>(Desired))
    {
        Selection.ActiveItemId = Equipment->GetEquipmentId();
        Equipment->SubmitInput(FBBBEquipmentEquipLocalControlPacket<>{});
    }
}

void FBBBCharacterInteractionLifecycleProcessor::UpdateMirror(FBBBCharacterInteractionUpdateContext &Context)
{
    auto &Selection = Context.RuntimeData.Interaction.InteractionSelectionState;
    AActor *Desired = Context.DesiredItem;

    // 镜像没有本地背包 收到新武器类型时在这里临时生成显示实例
    if (Context.PendingItemClass)
    {
        Desired = CreateMirrorItem(Context.Character, Context.PendingItemClass);
        if (!Desired)
        {
            return;
        }
    }

    if (!IsValid(Desired))
    {
        Desired = nullptr;
    }

    // 装备和换枪版本号都没变就跳过
    const bool bSameItem = Selection.ActiveMainHandInstance == Desired;
    const bool bSameGeneration = Context.DesiredGeneration == 0 || Selection.ActiveGeneration == Context.DesiredGeneration;
    if (bSameItem && bSameGeneration)
    {
        return;
    }

    // 镜像临时装备没有背包接管 换掉时直接销毁
    if (AActor *Previous = Selection.ActiveMainHandInstance)
    {
        Detach(Context.CharacterMesh, *Previous);
        Previous->Destroy();
    }

    const bool bHadBinding = Selection.ActiveGeneration > 0;
    Selection.ActiveMainHandInstance = nullptr;
    Selection.ActiveItemId = NAME_None;
    Selection.ActiveGeneration = Context.DesiredGeneration;

    // 对端切到空手时销毁旧实例即可结束
    if (!Desired)
    {
        return;
    }

    // 把临时装备挂到右手 挂接失败立刻销毁防止泄漏
    if (!ensureMsgf(Attach(Context.CharacterMesh, Context.RightHandSocketName, *Desired), TEXT("主手挂接失败 %s"), *GetNameSafe(Desired)))
    {
        Desired->Destroy();
        return;
    }

    Selection.ActiveMainHandInstance = Desired;

    // 只有中途换枪才通知播放掏枪动作 刚进入视野的初始快照不补播
    if (auto *Equipment = Cast<ABBBEquipment>(Desired))
    {
        Selection.ActiveItemId = Equipment->GetEquipmentId();
        if (bHadBinding)
        {
            Equipment->SubmitInput(FBBBEquipmentEquipAuthorityFactPacket<>{});
        }
    }
}

void FBBBCharacterInteractionLifecycleProcessor::Shutdown(FBBBCharacterInteractionUpdateContext &Context)
{
    auto &Selection = Context.RuntimeData.Interaction.InteractionSelectionState;

    // 角色关闭时卸下手上装备 镜像临时实例一并销毁
    if (AActor *Item = Selection.ActiveMainHandInstance)
    {
        Detach(Context.CharacterMesh, *Item);
        if (Context.bIsMirror)
        {
            Item->Destroy();
        }
    }

    Selection.ActiveMainHandInstance = nullptr;
    Selection.ActiveItemId = NAME_None;
    Selection.PendingItemId = NAME_None;
    Selection.bHasInteractionRequest = false;
}

AActor *FBBBCharacterInteractionLifecycleProcessor::CreateMirrorItem(ABBBCharacter &Character, TSubclassOf<AActor> ItemClass)
{
    UWorld *World = Character.GetWorld();
    AActor *Item = World && ItemClass ? World->SpawnActorDeferred<AActor>(ItemClass, FTransform::Identity,
        &Character, &Character, ESpawnActorCollisionHandlingMethod::AlwaysSpawn) : nullptr;
    if (Item)
    {
        Item->SetActorHiddenInGame(true);
        UGameplayStatics::FinishSpawningActor(Item, FTransform::Identity);
        Item->SetActorTickEnabled(false);
    }

    const auto *Equipment = Cast<ABBBEquipment>(Item);
    if (!IsValid(Item) || !Equipment || !Equipment->IsInitialized())
    {
        if (IsValid(Item))
        {
            Item->Destroy();
        }
        return nullptr;
    }

    return Item;
}

bool FBBBCharacterInteractionLifecycleProcessor::Attach(USkeletalMeshComponent &Mesh, FName Socket, AActor &Item)
{
    auto *Equipment = Cast<ABBBEquipment>(&Item);
    FTransform Offset;
    const bool bValid =
        Equipment && Equipment->GetEquipmentAnimationInstance() && Equipment->TryGetAttachmentOffset(Offset);
    if (!bValid || Item.GetOwner() != Mesh.GetOwner() || Socket.IsNone() || !Mesh.DoesSocketExist(Socket)
        || !Item.AttachToComponent(&Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket))
    {
        return false;
    }

    Item.SetActorRelativeTransform(Offset);
    Item.SetActorHiddenInGame(false);
    FBBBCharacterUpdatePipeline::RegisterItemTicks(Mesh, Item);
    Item.SetActorTickEnabled(true);
    return true;
}

void FBBBCharacterInteractionLifecycleProcessor::Detach(USkeletalMeshComponent &Mesh, AActor &Item)
{
    FBBBCharacterUpdatePipeline::UnregisterItemTicks(Mesh, Item);
    Item.SetActorHiddenInGame(true);
    Item.DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    const auto *Equipment = Cast<ABBBEquipment>(&Item);
    Item.SetActorTickEnabled(Equipment && Equipment->IsInitialized());
}
