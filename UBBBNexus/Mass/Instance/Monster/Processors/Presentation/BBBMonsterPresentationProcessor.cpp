#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Presentation/BBBMonsterPresentationProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterTraversalFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterSpecialFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpecialDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"

#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehavior.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterAuraFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterAvoidanceFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterPresentationStateFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterPresentationSmoothingFragment.h"
#include "Components/SkeletalMeshComponent.h"
#include "IAnimationBudgetAllocator.h"
#include "SkeletalMeshComponentBudgeted.h"
#include "Engine/World.h"
#include "Math/RandomStream.h"
#include "Misc/App.h"
#include "MassActorSubsystem.h"
#include "MassExecutionContext.h"
#include "MassMovementFragments.h"
#include "MassLODFragments.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterPresentationActor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterPresentationComponent.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Presentation/BBBMonsterPresentationStateProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Presentation/BBBMonsterVisualizationProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/HitReaction/BBBMonsterHitReactionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterHitReactionComponent.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMobilityFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterGroundFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterSoundPresentationComponent.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Spawn/BBBMonsterVariationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterInitializationPendingTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterDeathFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterGorePresentationComponent.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterBurningPresentationSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterGoreDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterGoreFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Presentation/BBBMonsterGoreProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterGibPresentationSubsystem.h"
#include "ProfilingDebugging/CountersTrace.h"

TRACE_DECLARE_INT_COUNTER(BBBMonsterBodyActors, TEXT("BBBMonster/BodyActors"));
TRACE_DECLARE_INT_COUNTER(BBBMonsterSimulatingCorpses, TEXT("BBBMonster/SimulatingCorpses"));

UBBBMonsterPresentationProcessor::UBBBMonsterPresentationProcessor()
    : MonsterQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Presentation;
    bRequiresGameThreadExecution = true;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::AllNetModes);
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterPresentationStateProcessor::StaticClass()->GetFName());
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterVisualizationProcessor::StaticClass()->GetFName());
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterGoreProcessor::StaticClass()->GetFName());
}

void UBBBMonsterPresentationProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    MonsterQuery.AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddRequirement<FMassViewerInfoFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddRequirement<FBBBMonsterHitReactionFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterMobilityFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterVariationFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterDeathFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterHealthFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterGoreFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterTraversalFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterSpecialFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
    MonsterQuery.AddRequirement<FBBBMonsterAuraFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterGroundFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterAvoidanceFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterPresentationStateFragment>(EMassFragmentAccess::ReadOnly);
    MonsterQuery.AddRequirement<FBBBMonsterPresentationSmoothingFragment>(EMassFragmentAccess::ReadWrite);
    MonsterQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
    MonsterQuery.AddTagRequirement<FBBBMonsterInitializationPendingTag>(EMassFragmentPresence::None);
}

void UBBBMonsterPresentationProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    const UWorld* World = Context.GetWorld();
    FBBBMonsterProfileScope ProfileScope(const_cast<UWorld*>(World), EBBBMonsterProfileSlot::Presentation);
    const float DeltaTime = Context.GetDeltaTimeSeconds();

    if (!ensureMsgf(World != nullptr && FMath::IsFinite(DeltaTime) && DeltaTime >= 0.0f,
        TEXT("[UBBBM]Monster presentation smoothing requires a valid world and time step")))
    {
        return;
    }

    const bool bRemote = World->GetNetMode() == NM_Client;
    const float Alpha = 1.0f - FMath::Exp(-DeltaTime / 0.1f);
    // 小怪转向或切换地面计算方式时位置可能轻微跳动 这里只平滑模型
    const float LocalAlphaXY = 1.0f - FMath::Exp(-DeltaTime / 0.032f);
    const float LocalAlphaZ = 1.0f - FMath::Exp(-DeltaTime / 0.06f);
    const float LocalAlphaRot = 1.0f - FMath::Exp(-DeltaTime / 0.055f);

    const float Now = World->GetTimeSeconds();
    World->GetSubsystem<UBBBMonsterGibPresentationSubsystem>()->AdvancePresentation(Now);
    auto* BurningSubsystem = World->GetSubsystem<UBBBMonsterBurningPresentationSubsystem>();
    const bool bStandalone = World->GetNetMode() == NM_Standalone;
    const uint32 WorldIdentity = World->GetUniqueID();
    int32 ActiveCorpses = 0;
    int32 BodyActors = 0;
    const bool bCanRenderGore = World->GetNetMode() != NM_DedicatedServer && FApp::CanEverRender();
    int32 RequiredGoreBudget = bCanRenderGore ? 8 : 0;
    int32 PrewarmGoreBudget = bCanRenderGore ? 1 : 0;
    int32 CorpseActivationsRemaining = 4;
    IAnimationBudgetAllocator* const AnimBudget = IAnimationBudgetAllocator::Get(const_cast<UWorld*>(World));
    // 更新尸体时顺便统计当前数量 优先准备需要立即显示的部件
    MonsterQuery.ForEachEntityChunk(Context, [Now, &ActiveCorpses, &BodyActors, &RequiredGoreBudget](FMassExecutionContext& Chunk)
    {
        const auto Actors = Chunk.GetFragmentView<FMassActorFragment>();
        const auto Network = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto Facts = Chunk.GetFragmentView<FBBBMonsterGoreFragment>();
        const auto Viewers = Chunk.GetFragmentView<FMassViewerInfoFragment>();
        for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
        {
            const AActor* RawActor = Actors[Index].Get();
            if (!RawActor)
            {
                continue;
            }
            auto* Actor = Cast<ABBBMonsterPresentationActor>(const_cast<AActor*>(RawActor));
            if (!Actor)
            {
                continue;
            }
            ++BodyActors;
            auto* Presentation = Actor->GetMonsterPresentation();
            const auto* Definition = Network[Index].Definition.Get();
            if (Presentation && Definition && Definition->Presentation && Presentation->IsCorpseSimulating())
            {
                Presentation->UpdateCorpsePresentation(Now, Definition->Presentation->Animation.CorpseSimulationDuration);
                ActiveCorpses += Presentation->IsCorpseSimulating() ? 1 : 0;
            }
            const bool bCloseGoreDetail = Viewers.IsEmpty()
                || Viewers[Index].ClosestViewerDistanceSq <= FMath::Square(1600.0f);
            if (RequiredGoreBudget > 0 && Definition && Definition->Presentation && Definition->Presentation->Gore
                && (bCloseGoreDetail || (Actor->GetMonsterMesh()->WasRecentlyRendered(0.2f)
                    && Actor->GetMonsterMesh()->GetPredictedLODLevel() <= 2)))
            {
                while (RequiredGoreBudget > 0
                    && Actor->GetMonsterGore()->PrepareNext(*Definition->Presentation->Gore, Facts[Index], true))
                {
                    --RequiredGoreBudget;
                }
            }
        }
    });
    TRACE_COUNTER_SET(BBBMonsterBodyActors, BodyActors);
    TRACE_COUNTER_SET(BBBMonsterSimulatingCorpses, ActiveCorpses);
    MonsterQuery.ForEachEntityChunk(Context, [bRemote, DeltaTime, Alpha, LocalAlphaXY, LocalAlphaZ, LocalAlphaRot, Now, bStandalone, WorldIdentity, BurningSubsystem, AnimBudget, &ActiveCorpses, &RequiredGoreBudget, &PrewarmGoreBudget, &CorpseActivationsRemaining](FMassExecutionContext& ChunkContext)
    {
        // 表现层只读取逻辑结果 不参与决策
        TArrayView<FMassActorFragment> Actors = ChunkContext.GetMutableFragmentView<FMassActorFragment>();
        const TConstArrayView<FTransformFragment> Transforms = ChunkContext.GetFragmentView<FTransformFragment>();
        const TConstArrayView<FMassVelocityFragment> Velocities = ChunkContext.GetFragmentView<FMassVelocityFragment>();
        const TConstArrayView<FBBBMonsterAvoidanceFragment> Avoidances = ChunkContext.GetFragmentView<FBBBMonsterAvoidanceFragment>();
        const TConstArrayView<FBBBMonsterPresentationStateFragment> PresentationStates = ChunkContext.GetFragmentView<FBBBMonsterPresentationStateFragment>();
        auto SmoothingStates = ChunkContext.GetMutableFragmentView<FBBBMonsterPresentationSmoothingFragment>();
        const auto Specials = ChunkContext.GetFragmentView<FBBBMonsterSpecialFragment>();
        const auto Auras = ChunkContext.GetFragmentView<FBBBMonsterAuraFragment>();
        const auto MobilityStates = ChunkContext.GetFragmentView<FBBBMonsterMobilityFragment>();
        const auto NetworkStates = ChunkContext.GetFragmentView<FBBBMonsterNetworkFragment>();
        const auto GoreStates = ChunkContext.GetFragmentView<FBBBMonsterGoreFragment>();
        const auto HitReactions = ChunkContext.GetFragmentView<FBBBMonsterHitReactionFragment>();
        const auto DeathStates = ChunkContext.GetFragmentView<FBBBMonsterDeathFragment>();
        const auto Variations = ChunkContext.GetFragmentView<FBBBMonsterVariationFragment>();
        const auto Traversals = ChunkContext.GetFragmentView<FBBBMonsterTraversalFragment>();
        const auto Grounds = ChunkContext.GetFragmentView<FBBBMonsterGroundFragment>();
        const auto Health = ChunkContext.GetFragmentView<FBBBMonsterHealthFragment>();
        const auto Viewers = ChunkContext.GetFragmentView<FMassViewerInfoFragment>();

        for (int32 Index = 0; Index < ChunkContext.GetNumEntities(); ++Index)
        {
            AActor* RawActor = Actors[Index].GetMutable();
            FBBBMonsterPresentationSmoothingFragment& Smoothing = SmoothingStates[Index];
            if (!RawActor)
            {
                Smoothing.LastActor.Reset();
                continue;
            }
            // 找到这只小怪当前使用的身体 Actor
            ABBBMonsterPresentationActor* MonsterActor = Cast<ABBBMonsterPresentationActor>(RawActor);

            if (!IsValid(MonsterActor))
            {
                Smoothing.LastActor.Reset();
                continue;
            }

            const FTransform& MonsterTransform = Transforms[Index].GetTransform();

            if (!ensureMsgf(!MonsterTransform.ContainsNaN(), TEXT("[UBBBM]Monster presentation received an invalid transform")))
            {
                Smoothing.LastActor.Reset();
                continue;
            }

            const bool bNewActor = Smoothing.LastActor.Get() != MonsterActor;
            if (bNewActor)
            {
                MonsterActor->GetMonsterPresentation()->ResetCorpsePresentation();
                MonsterActor->GetMonsterGore()->ResetPresentation();
                MonsterActor->SetActorEnableCollision(true);
                if (auto* Reaction = MonsterActor->GetMonsterHitReaction())
                {
                    Reaction->ResetPresentation();
                }
            }
            const double DistanceSquared = FVector::DistSquared(Smoothing.DisplayTransform.GetLocation(), MonsterTransform.GetLocation());
            const bool bLargeCorrection = DistanceSquared > FMath::Square(500.0);

            const bool bTransferCrowd = Smoothing.bFromCrowd && !bLargeCorrection;
            if ((bNewActor || bLargeCorrection) && !bTransferCrowd)
            {
                if (bRemote && !bNewActor && bLargeCorrection)
                {
                    UE_LOG(LogTemp, Verbose, TEXT("[UBBBM]Client presentation snap Entity=%d Distance=%.1f"),
                        ChunkContext.GetEntity(Index).Index, FMath::Sqrt(DistanceSquared));
                }

                Smoothing.DisplayTransform = MonsterTransform;
            }
            else if (bRemote || bTransferCrowd)
            {
                // 从群体显示切回独立模型时逐渐靠近最新位置 不把显示位置写回实体
                Smoothing.DisplayTransform.SetLocation(FMath::Lerp(
                    Smoothing.DisplayTransform.GetLocation(), MonsterTransform.GetLocation(), Alpha));
                Smoothing.DisplayTransform.SetRotation(FQuat::Slerp(
                    Smoothing.DisplayTransform.GetRotation(), MonsterTransform.GetRotation(), Alpha).GetNormalized());
            }
            else
            {
                // 单机和房主也要处理地面高度的小幅跳变 下落时另算
                const FVector CurLoc = Smoothing.DisplayTransform.GetLocation();
                const FVector DstLoc = MonsterTransform.GetLocation();
                const double DeltaZ = FMath::Abs(DstLoc.Z - CurLoc.Z);
                const bool bAirborne = !Grounds[Index].bGrounded;
                const bool bCrawling = MobilityStates[Index].bCrawling;
                const double NextZ = (bAirborne || bCrawling || DeltaZ > 35.0)
                    ? DstLoc.Z
                    : FMath::Lerp(CurLoc.Z, DstLoc.Z, static_cast<double>(LocalAlphaZ));
                Smoothing.DisplayTransform.SetLocation(FVector(
                    FMath::Lerp(CurLoc.X, DstLoc.X, static_cast<double>(LocalAlphaXY)),
                    FMath::Lerp(CurLoc.Y, DstLoc.Y, static_cast<double>(LocalAlphaXY)),
                    NextZ));
                Smoothing.DisplayTransform.SetRotation(FQuat::Slerp(
                    Smoothing.DisplayTransform.GetRotation(), MonsterTransform.GetRotation(), LocalAlphaRot).GetNormalized());
            }

            if (Smoothing.DisplayTransform.GetLocation().Equals(MonsterTransform.GetLocation(), 0.01))
            {
                Smoothing.DisplayTransform.SetLocation(MonsterTransform.GetLocation());
            }

            if (Smoothing.DisplayTransform.GetRotation().Equals(MonsterTransform.GetRotation(), 0.0001))
            {
                Smoothing.DisplayTransform.SetRotation(MonsterTransform.GetRotation());
            }

            Smoothing.LastActor = MonsterActor;
            Smoothing.bFromCrowd = false;

            // 同步实体位置和朝向到骨骼表现 Actor（过滤 0.15cm / 0.001 级微小抖动，减少冗余物理瞬移开销）
            const FTransform& CurrentTransform = MonsterActor->GetActorTransform();
            const bool bTransformChanged = bNewActor
                || !CurrentTransform.GetLocation().Equals(Smoothing.DisplayTransform.GetLocation(), 0.15)
                || !CurrentTransform.GetRotation().Equals(Smoothing.DisplayTransform.GetRotation(), 0.001);
            if (!MonsterActor->GetMonsterPresentation()->IsCorpseActive() && bTransformChanged)
            {
                MonsterActor->SetActorLocationAndRotation(
                    Smoothing.DisplayTransform.GetLocation(),
                    Smoothing.DisplayTransform.GetRotation(),
                    false,
                    nullptr,
                    ETeleportType::TeleportPhysics);
            }

            // 取得表现组件同步状态和移动速度
            UBBBMonsterPresentationComponent* Presentation = MonsterActor->GetMonsterPresentation();
            if (!ensureMsgf(Presentation != nullptr, TEXT("[UBBBM]Monster actor requires BBBMonsterPresentationComponent")))
            {
                continue;
            }

            const auto* Definition = NetworkStates[Index].Definition.Get();
            const bool bTank = Definition && Definition->Special && Definition->Special->Kind == EBBBMonsterSpecialKind::Tank;
            const FBBBMonsterSpecialFact CurrentSpecialFact = !Specials.IsEmpty() ? Specials[Index].Fact : FBBBMonsterSpecialFact{};
            FBBBMonsterSpecialFact AnimSpecialFact = CurrentSpecialFact;
            if (bTank && AnimSpecialFact.Phase == 6)
            {
                // Tank 集体强化复用 Phase 6 做网络同步，但不触发 Stalker 狂攻奔跑动画
                AnimSpecialFact.Phase = 0;
            }
            float RushDisplayDistanceCm = 0;
            if (AnimSpecialFact.Phase == 2)
            {
                // 远端冲撞的步相与已平滑的表现位置同步，始终限制在已确认的路程内。
                const FVector Forward = MonsterTransform.GetRotation().GetForwardVector().GetSafeNormal2D();
                const FVector DisplayOffset = Smoothing.DisplayTransform.GetLocation() - MonsterTransform.GetLocation();
                RushDisplayDistanceCm = FMath::Clamp(AnimSpecialFact.RushDistanceCm + static_cast<float>(DisplayOffset | Forward),
                    0.0f, AnimSpecialFact.RushDistanceCm);
            }
            Presentation->ApplySpecialFact(AnimSpecialFact, Velocities[Index].Value, RushDisplayDistanceCm);

            const FBBBMonsterPresentationStateFragment& PresentationState = PresentationStates[Index];
            const auto& Mobility = MobilityStates[Index];
            if (!Definition || !MonsterActor->ConfigurePresentation(Definition->Presentation))
            {
                continue;
            }
            auto* BodyMesh = MonsterActor->GetMonsterMesh();
            const auto Behavior = PresentationState.State;
            const bool bOrdinaryMovement = Behavior == EBBBMonsterBehavior::Idle
                || Behavior == EBBBMonsterBehavior::Patrol || Behavior == EBBBMonsterBehavior::Chase;
            if (Behavior != EBBBMonsterBehavior::Dead)
            {
                BodyMesh->bEnableUpdateRateOptimizations = true;
                const float ViewerDistSq = !Viewers.IsEmpty() ? Viewers[Index].ClosestViewerDistanceSq : 0.0f;
                // 超过 16m 的僵尸关闭动态 CSM 投影，带 15m/19m 滞回避免边界反复触发 MarkRenderStateDirty 重建代理
                const float ShadowThresholdSq = BodyMesh->CastShadow ? FMath::Square(1900.0f) : FMath::Square(1500.0f);
                const bool bWantShadow = Viewers.IsEmpty() || ViewerDistSq <= ShadowThresholdSq;
                if (BodyMesh->CastShadow != bWantShadow)
                {
                    BodyMesh->SetCastShadow(bWantShadow);
                }
                const bool bScreenPose = !Viewers.IsEmpty() && ViewerDistSq > FMath::Square(1000.0f)
                    && !bNewActor && bOrdinaryMovement && Traversals[Index].Fact.Kind == 0 && !Mobility.bCrawling
                    && !Mobility.IsStaggering(Now) && !Mobility.IsShocked(Now) && HitReactions[Index].Age > 0.5f
                    && !Health[Index].bBurning && Health[Index].DestroyedParts == 0 && CurrentSpecialFact.Phase == 0;
                // 遮挡或镜头后的中远距离身体保留最后一帧姿势 逻辑动画进度仍按 Mass 的当前事实推进
                BodyMesh->bUseScreenRenderStateForUpdate = bScreenPose;
                BodyMesh->VisibilityBasedAnimTickOption = bScreenPose
                    ? EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered
                    : EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
            }
            if (Behavior == EBBBMonsterBehavior::Dead)
            {
                if (BodyMesh->bUseScreenRenderStateForUpdate)
                {
                    // 死亡首次采样需要完整骨骼姿态 布娃娃仍由原有生命周期管理
                    BodyMesh->bUseScreenRenderStateForUpdate = false;
                    BodyMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
                }
                if (!Presentation->IsCorpseActive())
                {
                    // 未进入布娃娃而播放死亡动画期间禁止动画预算器/URO 降频停更，防止远中距死亡站桩、走近才倒下
                    BodyMesh->bEnableUpdateRateOptimizations = false;
                    if (AnimBudget)
                    {
                        if (auto* BudgetMesh = Cast<USkeletalMeshComponentBudgeted>(BodyMesh))
                        {
                            AnimBudget->ForceNextTickThisFrame(BudgetMesh);
                        }
                    }
                }
            }
            if (BurningSubsystem && Health[Index].bBurning && !MonsterActor->IsHidden()
                && BodyMesh->WasRecentlyRendered(0.35f) && BodyMesh->GetPredictedLODLevel() <= 2)
            {
                const float ViewerDistSq = !Viewers.IsEmpty() ? Viewers[Index].ClosestViewerDistanceSq : 0.0f;
                BurningSubsystem->QueueBurningBody(*BodyMesh, Velocities[Index].Value, Variations[Index].Seed, ViewerDistSq);
            }
            if (Definition && Definition->Presentation->Gore)
            {
                auto *Mesh = MonsterActor->GetMonsterMesh();
                const bool bCloseGoreDetail = Viewers.IsEmpty()
                    || Viewers[Index].ClosestViewerDistanceSq <= FMath::Square(1600.0f);
                if (RequiredGoreBudget > 0 && (bCloseGoreDetail || (Mesh->WasRecentlyRendered(0.2f) && Mesh->GetPredictedLODLevel() <= 2)))
                {
                    while (RequiredGoreBudget > 0
                        && MonsterActor->GetMonsterGore()->PrepareNext(*Definition->Presentation->Gore, GoreStates[Index], true))
                    {
                        --RequiredGoreBudget;
                    }
                }
                if (PrewarmGoreBudget > 0 && Mesh->WasRecentlyRendered(0.2f) && Mesh->GetPredictedLODLevel() <= 2
                    && MonsterActor->GetMonsterGore()->PrepareNext(*Definition->Presentation->Gore, GoreStates[Index], false))
                {
                    --PrewarmGoreBudget;
                }
                MonsterActor->GetMonsterGore()->Apply(
                    *Definition->Presentation->Gore, GoreStates[Index],
                    HitReactions[Index],
                    PresentationState.State == EBBBMonsterBehavior::Dead
                        ? DeathStates[Index].InitialVelocity : Velocities[Index].Value,
                    Variations[Index].Seed,
                    bNewActor,
                    bCloseGoreDetail);
            }
            Presentation->ApplyTraversalFact(
                Traversals[Index].Fact, Definition->Presentation);
            Presentation->ApplyVariationFacts(Variations[Index], PresentationState.LoopPhase);
            if (Definition)
            {
                const float Progress = Mobility.bCrawling ? FMath::Clamp((Now - Mobility.CrawlStartedAt) / Definition->CrawlTransitionDuration, 0.0f, 1.0f) : 0.0f;
                Presentation->ApplyMobilityState(Mobility.bCrawling, Progress,
                    FMath::Lerp(Definition->CapsuleHalfHeight, Definition->CrawlCapsuleHalfHeight, Progress));
            }
            // 将状态和速度交给表现组件选择动画
            Presentation->ApplyPresentationState(
                PresentationState.State,
                Velocities[Index].Value.Size2D(),
                PresentationState.StateEnteredTime,
                PresentationState.ActionId,
                PresentationState.ActionProgress);
            const bool bShocked = Mobility.IsShocked(Now);
            const float ShockAge = Now - Mobility.ShockStartedAt;
            const uint32 VariationSeed = Variations[Index].Seed;
            bool bShowStagger = Mobility.IsStaggering(Now);
            float StaggerProgress = Mobility.StaggerEndsAt > Mobility.StaggerStartedAt
                ? FMath::Clamp((Now - Mobility.StaggerStartedAt) / (Mobility.StaggerEndsAt - Mobility.StaggerStartedAt), 0.0f, 1.0f) : 0.0f;

            EBBBMonsterHitRegion StaggerRegion = Mobility.StaggerRegion;
            if (bShocked && bShowStagger)
            {
                // 低速错峰周期踉跄：按个体种子错开起手相位、独立慢速周期并轮换失衡部位，杜绝群体齐步抽搐
                const FRandomStream RecoilRandom(static_cast<int32>(VariationSeed ^ 0x243f6a88u));
                const float StartDelay = RecoilRandom.FRandRange(0.0f, 0.75f);
                const float CycleDuration = RecoilRandom.FRandRange(2.35f, 3.40f);
                if (ShockAge < StartDelay)
                {
                    bShowStagger = false;
                }
                else
                {
                    const float ActiveAge = ShockAge - StartDelay;
                    const int32 CycleIndex = FMath::FloorToInt(ActiveAge / CycleDuration);
                    const float CyclePhase = FMath::Fmod(ActiveAge, CycleDuration) / CycleDuration;
                    // 慢速平缓进退采样（0.08 -> 0.80 -> 0.08），消除周期首尾跳变
                    const float Wave = 0.5f - 0.5f * FMath::Cos(CyclePhase * UE_TWO_PI);
                    StaggerProgress = FMath::Lerp(0.08f, 0.82f, Wave);
                    static constexpr EBBBMonsterHitRegion ShockRegions[4] = {
                        EBBBMonsterHitRegion::Head,
                        EBBBMonsterHitRegion::LeftArm,
                        EBBBMonsterHitRegion::RightArm,
                        EBBBMonsterHitRegion::Torso
                    };
                    StaggerRegion = ShockRegions[(CycleIndex + RecoilRandom.RandRange(0, 3)) & 3];
                }
            }

            Presentation->ApplyStaggerState(bShowStagger, StaggerProgress, StaggerRegion);
            Presentation->ApplyHitReaction(HitReactions[Index]);
            uint8 BuffGlowTier = 0;
            if (Health[Index].CurrentHealth > 0.0f)
            {
                if (bTank && CurrentSpecialFact.Phase == 6)
                {
                    BuffGlowTier = 2;
                }
                else if (Auras[Index].FrenzyEndsAt > Now)
                {
                    BuffGlowTier = 1;
                }
            }
            MonsterActor->ApplyBuffGlowVisual(BuffGlowTier, DeltaTime, bNewActor);
            if (bShocked || Mobility.ShockStartedAt > 0.0f)
            {
                if (auto* Reaction = MonsterActor->GetMonsterHitReaction())
                {
                    const float PulseAge = ShockAge - (Mobility.bCrawling ? 0.0f : FBBBMonsterMobilityFragment::ShockRecoilSeconds);
                    Reaction->ApplyShockPose(Mobility.ShockStartedAt, PulseAge,
                        bShocked ? Mobility.ShockEndsAt - Now : 0.0f, Mobility.bCrawling, VariationSeed);
                }
            }
            if (Definition && PresentationState.State == EBBBMonsterBehavior::Dead && !Presentation->IsCorpseActive())
            {
                const float Age = Now - PresentationState.StateEnteredTime;
                const bool bSimulate = ActiveCorpses < 20 && CorpseActivationsRemaining > 0
                    && Age < Definition->Presentation->Animation.DeathAnimationDuration;
                if ((bSimulate || Age >= Definition->Presentation->Animation.DeathAnimationDuration) &&
                    Presentation->BeginCorpsePresentation(DeathStates[Index].InitialVelocity,
                        HitReactions[Index], Now, bSimulate))
                {
                    if (Presentation->IsCorpseSimulating())
                    {
                        ++ActiveCorpses;
                        --CorpseActivationsRemaining;
                    }
                    const uint8 LostParts = ChunkContext.GetFragmentView<FBBBMonsterHealthFragment>()[Index].DestroyedParts;
                    if (Definition->Presentation->Gore)
                    {
                        const auto& Wounds = GoreStates[Index].DismembermentPresets;
                        for (int32 WoundIndex = 0; WoundIndex < 5; ++WoundIndex)
                        {
                            const auto* Part = Definition->Presentation->Gore->Dismemberment->Find(Wounds[WoundIndex]);
                            if (Part && Part->DetachedSkin
                                && MonsterActor->GetMonsterMesh()->IsPhysicsStateCreated()
                                && MonsterActor->GetMonsterMesh()->bHasValidBodies
                                && (LostParts & (1u << static_cast<uint8>(Part->Region))) != 0)
                            {
                                MonsterActor->GetMonsterMesh()->SetAllBodiesBelowPhysicsDisabled(Part->Bone, true);
                            }
                        }
                    }
                }
            }
            if (auto* SoundPresentation = MonsterActor->GetMonsterSoundPresentation())
            {
                // 单机没有网络身份 声音使用世界内完整代际句柄 不创建网络事实
                const FMassEntityHandle Entity = ChunkContext.GetEntity(Index);
                const FGuid SoundInstance = bStandalone
                    ? FGuid(WorldIdentity, static_cast<uint32>(Entity.Index), static_cast<uint32>(Entity.SerialNumber), 1u)
                    : NetworkStates[Index].InstanceId;
                if (!SoundInstance.IsValid())
                {
                    continue;
                }

                EBBBMonsterBehavior VoiceState = PresentationState.State;
                uint32 VoiceAction = PresentationState.ActionId;
                float VoiceProgress = PresentationState.ActionProgress;
                if (PresentationState.State != EBBBMonsterBehavior::Dead && !Specials.IsEmpty())
                {
                    const auto& Special = Specials[Index].Fact;
                    if (Special.Phase == 1)
                    {
                        VoiceState = EBBBMonsterBehavior::Alert;
                    }
                    if (Special.Phase == 4)
                    {
                        VoiceState = EBBBMonsterBehavior::Attack;
                        VoiceAction = Special.Serial ^ 0x80000000u;
                        VoiceProgress = FMath::Clamp((Now - Special.StartedAt) / FMath::Max(Special.Duration, 0.01f), 0.0f, 1.0f);
                    }
                }
                SoundPresentation->ApplyFacts(
                    SoundInstance,
                    Definition ? Definition->Presentation->Sounds.Get() : nullptr,
                    VoiceState, VoiceAction, VoiceProgress,
                    HitReactions[Index],
                    Mobility.bCrawling, Velocities[Index].Value.Size2D(), Now, bNewActor);
                SoundPresentation->ApplyContactFacts(*MonsterActor->GetMonsterContactAudio(),
                    Grounds[Index].bGrounded,
                    Mobility.bCrawling, Velocities[Index].Value.Size2D(), Now, bNewActor);
            }
        }
    });
    if (BurningSubsystem)
    {
        BurningSubsystem->Flush(DeltaTime);
    }
}
