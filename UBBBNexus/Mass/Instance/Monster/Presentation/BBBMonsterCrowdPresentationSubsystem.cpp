#include "BBBMonsterCrowdPresentationSubsystem.h"

#include "Animation/AnimBank.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "PrimitiveSceneProxy.h"
#include "ProfilingDebugging/CountersTrace.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "SkeletalRenderPublic.h"
#include "SkinningSceneExtensionProxy.h"
#include "HAL/IConsoleManager.h"

TRACE_DECLARE_INT_COUNTER(BBBMonsterCrowdInstances, TEXT("BBBMonster/CrowdInstances"));
TRACE_DECLARE_INT_COUNTER(BBBMonsterCrowdComponents, TEXT("BBBMonster/CrowdComponents"));

namespace
{
    // 远处的小怪用实例网格显示 动画从预先烘焙的 AnimBank 读取
    TAutoConsoleVariable<int32> EnableCrowdCVar(TEXT("bbb.Monster.Crowd.Enable"), 1,
        TEXT("是否启用 GPU AnimBank Crowd 骨骼实例化渲染 1=启用 0=关闭"), ECVF_Default);

    // 同一段循环动作可以从不同进度开始 避免整群同时迈出同一只脚
    constexpr int32 UniqueClipCount = 9;
    constexpr int32 PhaseVariantsPerLoopClip = 3;

    int32 ResolveBankSlot(const int32 Sequence, const uint32 VariationSeed, const bool bFrozen, const int32 TotalSlots)
    {
        if (TotalSlots <= 0)
        {
            return 0;
        }
        static constexpr int32 UniqueSequenceRemap[13] = {0, 1, 2, 3, 3, 3, 4, 5, 4, 6, 7, 6, 8};
        const int32 ClipIdx = bFrozen ? 8 : ((Sequence >= 0 && Sequence < 13) ? UniqueSequenceRemap[Sequence] : 0);
        // 先看资源有没有为循环动作准备多组起始进度
        if (TotalSlots >= 8 * PhaseVariantsPerLoopClip + 1)
        {
            if (ClipIdx >= 8)
            {
                return 8 * PhaseVariantsPerLoopClip;
            }
            const int32 PhaseSlot = static_cast<int32>(VariationSeed % static_cast<uint32>(PhaseVariantsPerLoopClip));
            return ClipIdx * PhaseVariantsPerLoopClip + PhaseSlot;
        }
        return FMath::Clamp(ClipIdx, 0, TotalSlots - 1);
    }

    bool HasAnimatedProxy(const UInstancedSkinnedMeshComponent& Component)
    {
        const auto* Provider = Component.GetTransformProvider();
        const auto* RenderProxy = Component.GetSceneProxy();
        const auto* Skinning = RenderProxy ? RenderProxy->GetSkinningSceneExtensionProxy() : nullptr;
        return Provider && Provider->IsEnabled() && !Provider->IsCompiling() && Skinning
            && Skinning->UseInstancing() && Skinning->GetTransformProviderId() == Provider->GetTransformProviderID();
    }
}

UBBBMonsterCrowdPresentationSubsystem::UBBBMonsterCrowdPresentationSubsystem()
{
}

bool UBBBMonsterCrowdPresentationSubsystem::IsEnabled() const
{
    return EnableCrowdCVar.GetValueOnGameThread() > 0;
}

UInstancedSkinnedMeshComponent* UBBBMonsterCrowdPresentationSubsystem::GetOrCreateComponent(USkeletalMesh& Mesh)
{
    if (EnableCrowdCVar.GetValueOnGameThread() <= 0)
    {
        return nullptr;
    }
    if (auto* Existing = Components.FindRef(&Mesh).Get())
    {
        return Existing;
    }
    if (UnsupportedBodies.Contains(&Mesh) || Mesh.IsCompiling() || Mesh.GetLODNum() <= 0)
    {
        return nullptr;
    }
    if (!IsGPUSkinSceneExtensionEnabled())
    {
        static bool bLoggedDisabled = false;
        if (!bLoggedDisabled)
        {
            bLoggedDisabled = true;
            UE_LOG(LogTemp, Warning, TEXT("[BBBCrowd] IsGPUSkinSceneExtensionEnabled() == false, GPU Crowd disabled."));
        }
        return nullptr;
    }

    const auto* RenderData = Mesh.GetResourceForRendering();
    if (!RenderData)
    {
        return nullptr;
    }
    if (!RenderData->HasUnifiedBoneMap())
    {
        UE_LOG(LogTemp, Warning, TEXT("[BBBCrowd] Unsupported Mesh=%s Reason=NoUnifiedBoneMap"), *Mesh.GetPathName());
        UnsupportedBodies.Add(&Mesh);
        return nullptr;
    }

    // 检查已经保存的材质用法 避免在运行时修改主材质或显示默认灰材质
    for (const auto& Slot : Mesh.GetMaterials())
    {
        const auto* Material = Slot.MaterialInterface ? Slot.MaterialInterface->GetMaterial_Concurrent() : nullptr;
        if (!Material || !Material->GetUsageByFlag(MATUSAGE_InstancedSkinnedMesh))
        {
            UE_LOG(LogTemp, Warning, TEXT("[BBBCrowd] Unsupported Mesh=%s Reason=MissingInstancedSkinnedMeshUsage Mat=%s"),
                *Mesh.GetPathName(), *GetPathNameSafe(Material));
            UnsupportedBodies.Add(&Mesh);
            return nullptr;
        }
        if (Slot.MaterialInterface->IsCompiling())
        {
            return nullptr;
        }
    }

    // 加载当前模型对应的动画数据
    UAnimBank* Bank = LoadedBanks.FindRef(&Mesh).Get();
    if (!Bank)
    {
        const FString BankName = TEXT("AB_") + Mesh.GetName();
        const FString BankPath = FString::Printf(TEXT("/Game/_Project/Mass/Monster/Zombie/Crowd/%s.%s"), *BankName, *BankName);
        Bank = LoadObject<UAnimBank>(nullptr, *BankPath);
        if (!Bank)
        {
            UE_LOG(LogTemp, Warning, TEXT("[BBBCrowd] Missing AnimBank asset %s for Mesh=%s"), *BankPath, *Mesh.GetPathName());
            UnsupportedBodies.Add(&Mesh);
            return nullptr;
        }
        LoadedBanks.Add(&Mesh, Bank);
    }

#if WITH_EDITOR
    if (Bank->IsCompiling())
    {
        return nullptr;
    }
#endif

    const int32 EntryCount = Bank->GetData().Entries.Num();
    if (EntryCount <= 0)
    {
        return nullptr;
    }

    auto* Component = NewObject<UInstancedSkinnedMeshComponent>(this);
    Component->SetMobility(EComponentMobility::Movable);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetCanEverAffectNavigation(false);
    Component->SetGenerateOverlapEvents(false);
    Component->SetCastShadow(false);
    Component->SetVisibleInRayTracing(false);
    Component->bAffectDynamicIndirectLighting = false;
    Component->bAffectDistanceFieldLighting = false;
    // 距离裁剪由 Mass 决定 所有仍可见的僵尸继续采样姿势
    Component->SetAnimationMinScreenSize(-1.0f);
    Component->SetSkinnedAssetAndUpdate(&Mesh);
    Component->OverrideMinLOD(FMath::Min(2, Mesh.GetLODNum() - 1));
    Component->PrimaryComponentTick.bCanEverTick = false;

    auto* Provider = NewObject<UAnimBankData>(Component);
    Provider->AnimBankItems.Reserve(EntryCount);
    for (int32 SlotIdx = 0; SlotIdx < EntryCount; ++SlotIdx)
    {
        FAnimBankItem Item;
        Item.BankAsset = Bank;
        Item.SequenceIndex = SlotIdx;
        Provider->AnimBankItems.Add(Item);
    }
    if (!Provider->IsEnabled())
    {
        UE_LOG(LogTemp, Warning, TEXT("[BBBCrowd] AnimBankData not enabled for Mesh=%s Entries=%d"), *Mesh.GetName(), EntryCount);
        UnsupportedBodies.Add(&Mesh);
        return nullptr;
    }

    Component->SetTransformProvider(Provider);
    Component->RegisterComponentWithWorld(GetWorld());
    Components.Add(&Mesh, Component);
    UE_LOG(LogTemp, Log, TEXT("[BBBCrowd] Created AnimBank Crowd Component Mesh=%s Entries=%d"), *Mesh.GetName(), EntryCount);
    return Component;
}

bool UBBBMonsterCrowdPresentationSubsystem::HasPresentation(FMassEntityHandle Entity) const
{
    const auto* Instance = Instances.Find(Entity);
    const auto* Component = Instance ? Instance->Component.Get() : nullptr;
    return Component && Instance->Id.IsValid() && HasAnimatedProxy(*Component);
}

bool UBBBMonsterCrowdPresentationSubsystem::Prewarm(USkeletalMesh& Mesh)
{
    if (Components.Contains(&Mesh) || UnsupportedBodies.Contains(&Mesh))
    {
        return false;
    }
    return GetOrCreateComponent(Mesh) != nullptr;
}

bool UBBBMonsterCrowdPresentationSubsystem::Present(FMassEntityHandle Entity, USkeletalMesh& Mesh, const FTransform& Target,
    int32 Sequence, uint32 VariationSeed, float DeathProgress, const FVector& DeathDirection, float Alpha, FTransform& Display)
{
    auto* Component = GetOrCreateComponent(Mesh);
    const auto* Provider = Component ? Cast<UAnimBankData>(Component->GetTransformProvider()) : nullptr;
    if (!Provider)
    {
        return false;
    }
    const int32 TotalSlots = Provider->AnimBankItems.Num();
    if (TotalSlots <= 0)
    {
        return false;
    }
    auto& Instance = Instances.FindOrAdd(Entity);
    if (Instance.Component.Get() != Component)
    {
        RemoveInstance(Instance);
        Instance = {};
        Instance.Component = Component;
        Instance.Display = Target;
    }
    Instance.SeenFrame = Frame;
    const bool bDead = DeathProgress >= 0.0f;
    const int32 PoseSlot = ResolveBankSlot(Sequence, VariationSeed, bDead, TotalSlots);
    const bool bFall = bDead && DeathProgress < 1.0f && Instance.BankSlot != PoseSlot;
    const int32 BankSlot = bFall
        ? (Instance.Id.IsValid() ? Instance.BankSlot : ResolveBankSlot(Sequence, VariationSeed, false, TotalSlots))
        : PoseSlot;
    FTransform PoseTransform = Target;
    if (bFall)
    {
        const float Progress = FMath::SmoothStep(0.0f, 1.0f, DeathProgress);
        const FVector Push = DeathDirection.GetSafeNormal2D();
        const FVector Axis = Push.IsNearlyZero() ? Target.GetRotation().GetAxisY() : FVector::CrossProduct(FVector::UpVector, Push);
        const FQuat FallRotation(Axis, FMath::DegreesToRadians(82.0f * Progress));
        PoseTransform.SetRotation(FallRotation * Target.GetRotation());
        Instance.DeathTravel = Push * 110.0f;
    }
    if (bDead)
    {
        const float Travel = FMath::InterpEaseOut(0.0f, 1.0f, DeathProgress, 2.0f);
        PoseTransform.AddToTranslation(Instance.DeathTravel * Travel);
    }
    const double Distance = FVector::DistSquared(Instance.Display.GetLocation(), Target.GetLocation());
    const float Weight = bDead || Distance > FMath::Square(500.0) ? 1.0f : Alpha;
    FTransform Next;
    Next.Blend(Instance.Display, PoseTransform, Weight);

    if (!Instance.Id.IsValid())
    {
        Instance.Id = Component->AddInstance(Next, BankSlot, true);
        Instance.BankSlot = BankSlot;
    }
    else
    {
        const bool bSlotChanged = Instance.BankSlot != BankSlot;
        const bool bMoved = !Next.Equals(Instance.Display, 0.05);
        if (bSlotChanged && bMoved)
        {
            Component->UpdateInstance(Instance.Id, Next, BankSlot, true);
            Instance.BankSlot = BankSlot;
        }
        else if (bSlotChanged)
        {
            Component->SetInstanceAnimationIndex(Instance.Id, BankSlot);
            Instance.BankSlot = BankSlot;
        }
        else if (bMoved)
        {
            Component->SetInstanceTransform(Instance.Id, Next, true);
        }
    }
    Instance.Display = Next;
    Display = Next;
    if (!Instance.Id.IsValid() || !HasAnimatedProxy(*Component))
    {
        return false;
    }
    if (ReadyComponents.Contains(Component))
    {
        return true;
    }
    if (!Component->CheckPSOPrecachingAndBoostPriority())
    {
        ReadyComponents.Add(Component);
        return true;
    }
    return false;
}

void UBBBMonsterCrowdPresentationSubsystem::RemoveInstance(const FBBBMonsterCrowdInstance& Instance)
{
    if (auto* Component = Instance.Component.Get())
    {
        if (Instance.Id.IsValid())
        {
            Component->RemoveInstance(Instance.Id);
        }
    }
}

void UBBBMonsterCrowdPresentationSubsystem::EndFrame()
{
    for (auto It = Instances.CreateIterator(); It; ++It)
    {
        // 这帧没有再提交的实例已经离开群体显示 在帧末移除
        if (It.Value().SeenFrame != Frame)
        {
            RemoveInstance(It.Value());
            It.RemoveCurrent();
        }
    }
    // 保留已注册的组件和动画数据 下次重新出现时可以复用
    ++Frame;
    TRACE_COUNTER_SET(BBBMonsterCrowdInstances, Instances.Num());
    TRACE_COUNTER_SET(BBBMonsterCrowdComponents, Components.Num());
}

void UBBBMonsterCrowdPresentationSubsystem::Deinitialize()
{
    for (const auto& Pair : Components)
    {
        if (Pair.Value)
        {
            Pair.Value->DestroyComponent();
        }
    }
    Components.Reset();
    LoadedBanks.Reset();
    Instances.Reset();
    UnsupportedBodies.Reset();
    ReadyComponents.Reset();
    Super::Deinitialize();
}
