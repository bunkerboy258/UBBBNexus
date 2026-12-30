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

#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBLocomotionAnimSet.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Animation/FBBBUpperBodyMontageLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/AuthorityFact/Animation/FBBBUpperBodyMontageAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/LocalControl/Reload/FBBBEquipmentInterruptReloadLocalControlPacket.h"
#include "Animation/AnimMontage.h"

namespace
{
const FBBBBodyPosture *TransferPose(ABBBEquipment &Item, const FBBBHandAction &Hand)
{
    const auto *Definition = Item.GetDefinition();
    return Definition && Definition->CharacterMotionSet
        ? &Definition->CharacterMotionSet->Posture(Hand.bCrouched, Hand.bShouldered) : nullptr;
}

/** 收枪和取枪都使用实际装备 不复制第二把仅用于显示的枪 */
bool SetGrip(FBBBCharacterInteractionUpdateContext &Context, ABBBEquipment &Item, const FBBBHandAction &Hand)
{
    FName Bone = Context.RightHandSocketName;
    FTransform Offset;
    if (Hand.IsOnBack())
    {
        const auto *Posture = TransferPose(Item, Hand);
        if (!Posture)
        {
            return false;
        }
        Bone = TEXT("spine_03");
        Offset = Hand.bDrawing ? Posture->DrawBackGrip : Posture->StowBackGrip;
    }
    else if (!Item.TryGetAttachmentOffset(Offset))
    {
        return false;
    }

    if (!Context.CharacterMesh.DoesSocketExist(Bone)
        || !Item.AttachToComponent(&Context.CharacterMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Bone))
    {
        return false;
    }
    Item.SetActorRelativeTransform(Offset);
    return true;
}

bool BeginTransfer(FBBBCharacterInteractionUpdateContext &Context, ABBBEquipment &Item,
    FBBBHandAction &Hand, const bool bDraw)
{
    FBBBHandAction Next;
    Next.Serial = Hand.Serial + 1;
    Next.Revision = Hand.Revision + 1;
    Next.bDrawing = bDraw;
    Next.bStowing = !bDraw;
    Next.bCrouched = Context.Character.bIsCrouched;
    Next.bShouldered = Context.Character.IsAimingWeapon() || (!bDraw && Context.Character.IsShoulderingWeapon());
    Next.StartTime = Context.Character.GetActionTime();
    const auto *Pose = TransferPose(Item, Next);
    if (!Pose)
    {
        return false;
    }
    UAnimMontage *Clip = bDraw ? Pose->Draw.Get() : Pose->Stow.Get();
    if (!ensureMsgf(Clip && SetGrip(Context, Item, Next), TEXT("装备收取缺少挂点或姿势")))
    {
        return false;
    }

    Hand = Next;
    if (Item.IsReloading())
    {
        Item.SubmitInput(FBBBEquipmentInterruptReloadLocalControlPacket<>{});
    }
    Context.Character.SubmitInput(FBBBUpperBodyMontageLocalControlPacket{Clip});
    return true;
}

void FinishTransfer(FBBBHandAction &Hand)
{
    Hand.bDrawing = false;
    Hand.bStowing = false;
    Hand.bTransferred = false;
    ++Hand.Revision;
}
}

void FBBBCharacterInteractionLifecycleProcessor::Update(FBBBCharacterInteractionUpdateContext &Context) const
{
    if (!Context.bHasSelectionResult)
    {
        return;
    }

    if (Context.bIsMirror)
    {
        UpdateMirror(Context);
        RestoreTransfer(Context);
        return;
    }

    UpdateLocal(Context);
}

void FBBBCharacterInteractionLifecycleProcessor::UpdateLocal(FBBBCharacterInteractionUpdateContext &Context)
{
    auto &Selection = Context.RuntimeData.Interaction.InteractionSelectionState;
    auto &Hand = Selection.HandAction;
    auto *Previous = Cast<ABBBEquipment>(Selection.ActiveMainHandInstance);
    AActor *Desired = IsValid(Context.DesiredItem) ? Context.DesiredItem : nullptr;
    const bool bAllowed = Context.Character.IsItemUsable() && !Context.RuntimeData.Interaction.ReadInteractionUseState().bBusy;
    bool bReturned = false;
    if (Hand.IsActive())
    {
        // 生命状态接管时保持实际持有关系 清空原动作 复原手部挂接
        if (!bAllowed || !IsValid(Previous))
        {
            FinishTransfer(Hand);
            if (IsValid(Previous))
            {
                ensure(SetGrip(Context, *Previous, Hand));
            }
            return;
        }
        if (!Hand.bTransferred && Selection.TransferSerial == Hand.Serial)
        {
            Hand.bTransferred = true;
            ++Hand.Revision;
            ensure(SetGrip(Context, *Previous, Hand));
        }
        if (Selection.FinishSerial != Hand.Serial)
        {
            return;
        }
        bReturned = Hand.bStowing;
        FinishTransfer(Hand);
        if (!bReturned || Selection.ActiveMainHandInstance == Desired)
        {
            ensure(SetGrip(Context, *Previous, Hand));
        }
    }

    if (Selection.ActiveMainHandInstance == Desired || !bAllowed)
    {
        return;
    }
    if (IsValid(Previous))
    {
        if (!bReturned && BeginTransfer(Context, *Previous, Hand, false))
        {
            return;
        }
        Detach(Context.CharacterMesh, *Previous);
    }
    Selection.ActiveMainHandInstance = nullptr;
    Selection.ActiveItemId = NAME_None;
    ++Selection.ActiveGeneration;
    if (!Desired)
    {
        return;
    }
    if (!ensureMsgf(Attach(Context.CharacterMesh, Context.RightHandSocketName, *Desired), TEXT("主手挂接失败 %s"), *GetNameSafe(Desired)))
    {
        return;
    }

    Selection.ActiveMainHandInstance = Desired;
    if (auto *Equipment = Cast<ABBBEquipment>(Desired))
    {
        Selection.ActiveItemId = Equipment->GetEquipmentId();
        Equipment->SubmitInput(FBBBEquipmentEquipLocalControlPacket<>{});
        BeginTransfer(Context, *Equipment, Hand, true);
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


void FBBBCharacterInteractionLifecycleProcessor::RestoreTransfer(FBBBCharacterInteractionUpdateContext &Context)
{
    auto &Selection = Context.RuntimeData.Interaction.InteractionSelectionState;
    if (Context.DesiredGeneration == 0 || Context.DesiredGeneration != Selection.ActiveGeneration)
    {
        return;
    }

    const auto &Next = Selection.PendingHandAction;
    const bool bStart = Next.IsActive() && (!Selection.HandAction.IsActive() || Selection.HandAction.Serial != Next.Serial);
    const bool bWasOnBack = Selection.HandAction.IsOnBack();
    Selection.HandAction = Next;
    auto *Item = Cast<ABBBEquipment>(Selection.ActiveMainHandInstance);
    if (!Item)
    {
        return;
    }

    if (bWasOnBack || Next.IsOnBack())
    {
        ensure(SetGrip(Context, *Item, Next));
    }
    if (bStart)
    {
        const auto *Pose = TransferPose(*Item, Next);
        if (Pose)
        {
            UAnimMontage *Clip = Next.bDrawing ? Pose->Draw.Get() : Pose->Stow.Get();
            if (Clip && Context.Character.GetActionTime() - Next.StartTime < Clip->GetPlayLength())
            {
                Context.Character.SubmitInput(FBBBUpperBodyMontageAuthorityFactPacket{Clip});
            }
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
    Selection.HandAction = {};
    Selection.PendingHandAction = {};
    Selection.TransferSerial = 0;
    Selection.FinishSerial = 0;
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
