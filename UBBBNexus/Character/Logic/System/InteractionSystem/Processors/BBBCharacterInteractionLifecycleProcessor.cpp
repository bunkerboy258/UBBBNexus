#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterInteractionLifecycleProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/Context/BBBCharacterInteractionUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Logic/Core/Update/BBBCharacterUpdatePipeline.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Equipment/FBBBEquipmentEquipLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/AuthorityFact/Equipment/FBBBEquipmentEquipAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Base/BBBConsumable.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Base/Config/BBBConsumableDefinition.h"
#include "BBBWork/UBBBNexus/Item/Consumable/Base/Input/LocalControl/Use/FBBBConsumableFinishLocalControlPacket.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void FBBBCharacterInteractionLifecycleProcessor::Update(FBBBCharacterInteractionUpdateContext &Context) const
{
    if (!Context.bHasSelectionResult)
    {
        return;
    }
    auto &Selection = Context.RuntimeData.Interaction.InteractionSelectionState;
    // 1. 有需要就先造一个装备 Actor
    // NOTE: 仅镜像路径会由 PendingItemClass 在此调用 Create 临时生成 非镜像真实装备由 ItemSystem 入包或恢复背包时提前生成
    if (Context.PendingItemClass)
    {
        Context.DesiredItem = Create(Context.Character, Context.PendingItemClass);
        if (!Context.DesiredItem)
        {
            return;
        }
    }
    if (!IsValid(Context.DesiredItem))
    {
        Context.DesiredItem = nullptr;
    }
    // 2. 没换装备就跳过
    if (Selection.ActiveMainHandInstance == Context.DesiredItem
        && (!Context.bIsMirror || Context.DesiredGeneration == 0 || Selection.ActiveGeneration == Context.DesiredGeneration))
    {
        return;
    }
    // 3. 把旧装备从手里摘下来
    if (AActor *Previous = Selection.ActiveMainHandInstance)
    {
        // 本机卸下的物品可能还放在背包里 这里只解除挂接
        // 镜像的临时实例没有背包接管 换掉以后要在这里销毁
        Detach(Context.CharacterMesh, *Previous);
        if (Context.bIsMirror)
        {
            Previous->Destroy();
        }
    }
    const bool bHadBinding = Selection.ActiveGeneration > 0;
    Selection.ActiveMainHandInstance = nullptr;
    Selection.ActiveItemId = NAME_None;
    if (Context.bIsMirror)
    {
        Selection.ActiveGeneration = Context.DesiredGeneration;
    }
    if (!Context.bIsMirror)
    {
        ++Selection.ActiveGeneration;
    }
    // 4. 把新装备挂到右手上
    AActor *Desired = Context.DesiredItem;
    if (!Desired)
    {
        return;
    }
    if (!ensureMsgf(Attach(Context.CharacterMesh, Context.RightHandSocketName, *Desired), TEXT("主手挂接失败 %s"), *GetNameSafe(Desired)))
    {
        if (Context.bIsMirror)
        {
            Desired->Destroy();
        }
        return;
    }
    // 挂接成功才把目标记作当前实际拿着的物品
    Selection.ActiveMainHandInstance = Desired;
    // 5. 通知装备已切到主手
    if (auto *Equipment = Cast<ABBBEquipment>(Desired))
    {
        Selection.ActiveItemId = Equipment->GetEquipmentId();
        // 装备动作只来自真正的主手关系变更 初始镜像快照不补播
        if (!Context.bIsMirror)
        {
            Equipment->SubmitInput(FBBBEquipmentEquipLocalControlPacket<>{});
        }
        if (Context.bIsMirror && bHadBinding)
        {
            Equipment->SubmitInput(FBBBEquipmentEquipAuthorityFactPacket<>{});
        }
    }
}

void FBBBCharacterInteractionLifecycleProcessor::Shutdown(FBBBCharacterInteractionUpdateContext &Context)
{
    auto &Selection = Context.RuntimeData.Interaction.InteractionSelectionState;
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

AActor *FBBBCharacterInteractionLifecycleProcessor::Create(ABBBCharacter &Character, TSubclassOf<AActor> ItemClass)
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
