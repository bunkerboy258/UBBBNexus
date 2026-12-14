#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Presentation/BBBMonsterVisualizationProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassProcessingGroups.h"

#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"
#include "MassCommonTypes.h"
#include "MassActorSubsystem.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "MassLODSubsystem.h"
#include "Misc/App.h"
#include "RHI.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterInitializationPendingTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterCrowdPresentationSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterGibPresentationSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterBloodPresentationSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterPresentationStateFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterPresentationSmoothingFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterGoreFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterTraversalFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMobilityFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/HitReaction/BBBMonsterHitReactionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Spawn/BBBMonsterVariationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterSpecialFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterGoreDefinition.h"
#include "BBBMonsterPresentationStateProcessor.h"
#include "BBBMonsterVisualizationLODProcessor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Core/BBBMonsterFrameSnapshotSubsystem.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/IConsoleManager.h"

namespace
{
    TAutoConsoleVariable<int32> MaxHostHighDetailActors(TEXT("bbb.Monster.Host.MaxHighDetailActors"), 24,
        TEXT("Listen Server 房主端同时活跃的高模骨骼僵尸 Actor 硬上限 超出自动转 GPU Crowd"), ECVF_Default);
    TAutoConsoleVariable<int32> MaxClientHighDetailActors(TEXT("bbb.Monster.Client.MaxHighDetailActors"), 36,
        TEXT("单机或客机端同时活跃的高模骨骼僵尸 Actor 硬上限 超出自动转 GPU Crowd"), ECVF_Default);
    TAutoConsoleVariable<int32> MaxActorPromotionsPerFrame(TEXT("bbb.Monster.MaxActorPromotionsPerFrame"), 2,
        TEXT("单帧允许从 GPU Crowd 或新激活晋升为高模骨骼 Actor 的数量上限 抑制瞬时卡顿尖峰"), ECVF_Default);
    TAutoConsoleVariable<float> MinActorResidencySeconds(TEXT("bbb.Monster.MinActorResidencySeconds"), 2.0f,
        TEXT("高模骨骼 Actor 最小驻留秒数 防止近距离尸潮边界反复销毁重建抖动"), ECVF_Default);
}

UBBBMonsterVisualizationProcessor::UBBBMonsterVisualizationProcessor()
    : CrowdQuery(*this)
{
    bAutoRegisterWithProcessingPhases = true;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = BBBMassProcessingGroups::Presentation;
    bRequiresGameThreadExecution = true;
    ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::AllNetModes);
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterVisualizationLODProcessor::StaticClass()->GetFName());
    ExecutionOrder.ExecuteAfter.Add(UBBBMonsterPresentationStateProcessor::StaticClass()->GetFName());
}

void UBBBMonsterVisualizationProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    // 保留引擎表现查询后 仅筛选小怪实体
    Super::ConfigureQueries(EntityManager);

    // 让可视化查询只处理小怪实体
    EntityQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
    EntityQuery.AddTagRequirement<FBBBMonsterInitializationPendingTag>(EMassFragmentPresence::None);

    CrowdQuery.AddTagRequirement<FBBBMonsterTag>(EMassFragmentPresence::All);
    CrowdQuery.AddTagRequirement<FBBBMonsterInitializationPendingTag>(EMassFragmentPresence::None);
    CrowdQuery.AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadOnly);
    CrowdQuery.AddRequirement<FMassRepresentationLODFragment>(EMassFragmentAccess::ReadWrite);
    CrowdQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    CrowdQuery.AddRequirement<FBBBMonsterNetworkFragment>(EMassFragmentAccess::ReadOnly);
    CrowdQuery.AddRequirement<FBBBMonsterPresentationStateFragment>(EMassFragmentAccess::ReadOnly);
    CrowdQuery.AddRequirement<FBBBMonsterPresentationSmoothingFragment>(EMassFragmentAccess::ReadWrite);
    CrowdQuery.AddRequirement<FBBBMonsterGoreFragment>(EMassFragmentAccess::ReadOnly);
    CrowdQuery.AddRequirement<FBBBMonsterTraversalFragment>(EMassFragmentAccess::ReadOnly);
    CrowdQuery.AddRequirement<FBBBMonsterMobilityFragment>(EMassFragmentAccess::ReadOnly);
    CrowdQuery.AddRequirement<FBBBMonsterHitReactionFragment>(EMassFragmentAccess::ReadOnly);
    CrowdQuery.AddRequirement<FBBBMonsterVariationFragment>(EMassFragmentAccess::ReadOnly);
    CrowdQuery.AddRequirement<FBBBMonsterSpecialFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
}

void UBBBMonsterVisualizationProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    UWorld* World = Context.GetWorld();
    FBBBMonsterProfileScope ProfileScope(World, EBBBMonsterProfileSlot::Visualization);
    if (!World || !FApp::CanEverRender() || GUsingNullRHI || World->GetNetMode() == NM_DedicatedServer)
    {
        Super::Execute(EntityManager, Context);
        return;
    }
    auto* Crowd = World->GetSubsystem<UBBBMonsterCrowdPresentationSubsystem>();
    auto* LOD = World->GetSubsystem<UMassLODSubsystem>();
    if (!Crowd || !LOD)
    {
        Super::Execute(EntityManager, Context);
        return;
    }

    TRACE_CPUPROFILER_EVENT_SCOPE(BBBMonsterUpdateCrowdPresentation);
    struct FLocalViewerInfo
    {
        FVector Location;
        FVector Forward;
    };
    TArray<FLocalViewerInfo, TInlineAllocator<2>> Views;
    for (const auto& Viewer : LOD->GetViewers())
    {
        if (const auto* Controller = Viewer.GetPlayerController();
            Viewer.Handle.IsValid() && Viewer.bEnabled && Controller && Controller->GetLocalPlayer())
        {
            Views.Add({Viewer.Location, Viewer.Rotation.Vector()});
        }
    }

    static const IConsoleVariable* SpawnAudit = IConsoleManager::Get().FindConsoleVariable(TEXT("bbb.Monster.Spawn.Audit"));
    const bool bAudit = SpawnAudit && SpawnAudit->GetInt() != 0;
    TArray<TPair<FMassEntityHandle, FMassRepresentationLODFragment>> Restore;
    Restore.Reserve(512);
    const bool bCrowdEnabled = Crowd->IsEnabled();
    const float Now = World->GetTimeSeconds();
    const float DeltaSeconds = FMath::Max(0.0f, Context.GetDeltaTimeSeconds());
    const float Alpha = 1.0f - FMath::Exp(-DeltaSeconds / 0.055f);
    const bool bListenServer = World->GetNetMode() == NM_ListenServer;
    const int32 MaxHighDetailActors = FMath::Max(4, bListenServer
        ? MaxHostHighDetailActors.GetValueOnGameThread()
        : MaxClientHighDetailActors.GetValueOnGameThread());
    const int32 MaxPromotions = FMath::Max(1, MaxActorPromotionsPerFrame.GetValueOnGameThread());
    const float MinResidency = FMath::Max(0.25f, MinActorResidencySeconds.GetValueOnGameThread());
    // 靠近时切到独立模型 走远一点再切回去 避免在同一条距离线上反复换模型
    const double PromoteActorDistSq = bListenServer ? FMath::Square(1400.0) : FMath::Square(2000.0);
    const double KeepActorDistSq = bListenServer ? FMath::Square(1850.0) : FMath::Square(2500.0);
    constexpr double UrgentCriticalDistSq = FMath::Square(650.0);

    if (!Views.IsEmpty())
    {
        struct FActorQuotaCandidate
        {
            FMassEntityHandle Entity;
            double DistSq = 0.0;
            double SortScore = 0.0;
            float ResidencyAge = 0.0f;
            bool bCritical = false;
            bool bHasActor = false;
            bool bProtected = false;
        };
        TArray<FActorQuotaCandidate> ExistingActors;
        TArray<FActorQuotaCandidate> PromotionCandidates;
        ExistingActors.Reserve(MaxHighDetailActors + 16);
        PromotionCandidates.Reserve(128);
        TSet<FMassEntityHandle> SeenActors;
        SeenActors.Reserve(MaxHighDetailActors + 16);
        int32 PrewarmBudget = 1;
        auto* Gibs = World->GetSubsystem<UBBBMonsterGibPresentationSubsystem>();
        auto* Blood = World->GetSubsystem<UBBBMonsterBloodPresentationSubsystem>();

        // 第一遍收集已经有身体的实体和需要新建身体的候选
        CrowdQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Chunk)
        {
            const auto Levels = Chunk.GetFragmentView<FMassRepresentationLODFragment>();
            const auto Actors = Chunk.GetFragmentView<FMassActorFragment>();
            const auto Networks = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
            const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
            const auto States = Chunk.GetFragmentView<FBBBMonsterPresentationStateFragment>();
            const auto Gore = Chunk.GetFragmentView<FBBBMonsterGoreFragment>();
            const auto Traversal = Chunk.GetFragmentView<FBBBMonsterTraversalFragment>();
            const auto Mobility = Chunk.GetFragmentView<FBBBMonsterMobilityFragment>();
            const auto Hits = Chunk.GetFragmentView<FBBBMonsterHitReactionFragment>();
            const auto Specials = Chunk.GetFragmentView<FBBBMonsterSpecialFragment>();
            for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
            {
                if (!Networks[Index].Definition.IsValid())
                {
                    continue;
                }
                const auto* Settings = Networks[Index].Definition->Presentation.Get();
                if (!Settings || !Settings->Gore || !Settings->Gore->Body)
                {
                    continue;
                }
                // 第一次遇到这套外观时分批准备群体模型和受伤表现资源
                if (PrewarmBudget > 0 && !WarmedDefinitions.Contains(Settings))
                {
                    WarmedDefinitions.Add(Settings);
                    Crowd->Prewarm(*Settings->Gore->Body);
                    if (Gibs)
                    {
                        Gibs->Prepare(*Settings);
                    }
                    if (Blood && Settings->Blood)
                    {
                        Blood->Prepare(*Settings->Blood);
                    }
                    --PrewarmBudget;
                }
                if (Levels[Index].LOD >= EMassLOD::Off)
                {
                    continue;
                }
                const auto Entity = Chunk.GetEntity(Index);
                const bool bHasActor = Actors[Index].Get() != nullptr;
                const FVector Location = Transforms[Index].GetTransform().GetLocation();
                double DistanceSquared = TNumericLimits<double>::Max();
                bool bInFrontOfView = false;
                for (const auto& View : Views)
                {
                    const FVector Offset = Location - View.Location;
                    const double D2 = Offset.SizeSquared();
                    if (D2 < DistanceSquared)
                    {
                        DistanceSquared = D2;
                    }
                    if (D2 <= FMath::Square(550.0) || FVector::DotProduct(Offset, View.Forward) >= 0.0)
                    {
                        bInFrontOfView = true;
                    }
                }
                // 镜头外且不贴身的个体往后排 把有限的独立模型优先留给眼前的小怪
                const double SortScore = bInFrontOfView ? DistanceSquared : (DistanceSquared + FMath::Square(2500.0));
                const auto& State = States[Index];
                const bool bCorpse = State.State == EBBBMonsterBehavior::Dead;
                const float CorpseAge = bCorpse ? FMath::Max(0.0f, Now - State.StateEnteredTime) : 0.0f;
                const bool bSettled = bCorpse && CorpseAge >=
                    Settings->Animation.DeathAnimationDuration + Settings->Animation.CorpseSimulationDuration;
                bool bDismembered = false;
                for (const uint8 Preset : Gore[Index].DismembermentPresets)
                {
                    bDismembered |= Preset != 0;
                }
                // 远处倒下的个体已经能用群体模型显示 不必都临时分配独立身体
                const bool bFreshCorpseForPromotion = bCorpse && CorpseAge < 0.25f && DistanceSquared <= KeepActorDistSq;
                const bool bCorpseNeedsActor = bHasActor ? (bCorpse && !bSettled) : bFreshCorpseForPromotion;
                const bool bCritical = State.State == EBBBMonsterBehavior::Attack || bCorpseNeedsActor
                    || (!bCorpse && bDismembered) || (!bCorpse && Hits[Index].Age < 0.35f) || Traversal[Index].Fact.Kind != 0
                    || (!bCorpse && Mobility[Index].bCrawling) || (!bCorpse && Mobility[Index].IsStaggering(Now))
                    || (!bCorpse && Mobility[Index].IsShocked(Now))
                    || (!bCorpse && !Specials.IsEmpty() && Specials[Index].Fact.Phase != 0);

                if (bHasActor)
                {
                    SeenActors.Add(Entity);
                    const float AssignedAt = ActorAssignedAtTime.FindOrAdd(Entity, Now);
                    const float Age = FMath::Max(0.0f, Now - AssignedAt);
                    // 已经有独立模型的对象先检查距离 状态和最短保留时间
                    const bool bShouldKeep = !bSettled && (bCritical || DistanceSquared <= KeepActorDistSq || Age < MinResidency);
                    if (bShouldKeep)
                    {
                        const bool bProtected = bCritical || Age < MinResidency || DistanceSquared <= UrgentCriticalDistSq;
                        ExistingActors.Add({Entity, DistanceSquared, SortScore, Age, bCritical, true, bProtected});
                    }
                    else
                    {
                        ActorAssignedAtTime.Remove(Entity);
                    }
                }
                else if (!bSettled && (bCritical || (!bCorpse && DistanceSquared <= PromoteActorDistSq)))
                {
                    PromotionCandidates.Add({Entity, DistanceSquared, SortScore, 0.0f, bCritical, false, false});
                }
            }
        });

        // 清理已失去 Actor 的过期驻留记录
        for (auto It = ActorAssignedAtTime.CreateIterator(); It; ++It)
        {
            if (!SeenActors.Contains(It.Key()))
            {
                It.RemoveCurrent();
            }
        }

        // 优先保留现有模型 超过上限再从优先级低且允许切换的对象中腾位置
        ExistingActors.Sort([](const FActorQuotaCandidate& A, const FActorQuotaCandidate& B)
        {
            if (A.bCritical != B.bCritical)
            {
                return A.bCritical;
            }
            if (A.bProtected != B.bProtected)
            {
                return A.bProtected;
            }
            return A.SortScore < B.SortScore;
        });

        PromotionCandidates.Sort([](const FActorQuotaCandidate& A, const FActorQuotaCandidate& B)
        {
            if (A.bCritical != B.bCritical)
            {
                return A.bCritical;
            }
            return A.SortScore < B.SortScore;
        });

        TSet<FMassEntityHandle> AllowedActors;
        AllowedActors.Reserve(MaxHighDetailActors);
        int32 PromotionsUsed = 0;
        int32 DemotionsCount = 0;

        // 名额已满时给贴身的小怪让位 限制每帧替换的数量
        int32 UrgentReplacements = 0;
        if (ExistingActors.Num() >= MaxHighDetailActors && !PromotionCandidates.IsEmpty()
            && PromotionCandidates[0].bCritical && PromotionCandidates[0].DistSq <= UrgentCriticalDistSq)
        {
            for (int32 Rev = ExistingActors.Num() - 1; Rev >= 0; --Rev)
            {
                if (!ExistingActors[Rev].bProtected && ExistingActors[Rev].DistSq > UrgentCriticalDistSq)
                {
                    ActorAssignedAtTime.Remove(ExistingActors[Rev].Entity);
                    ExistingActors.RemoveAt(Rev);
                    ++DemotionsCount;
                    ++UrgentReplacements;
                    break;
                }
            }
        }

        for (const FActorQuotaCandidate& Existing : ExistingActors)
        {
            if (AllowedActors.Num() < MaxHighDetailActors)
            {
                AllowedActors.Add(Existing.Entity);
            }
            else
            {
                ActorAssignedAtTime.Remove(Existing.Entity);
                ++DemotionsCount;
            }
        }

        // 旧模型还没交还时仍然占一个名额 等释放后再给新的候选
        const int32 PromotionCap = FMath::Min(FMath::Max(MaxPromotions, UrgentReplacements),
            FMath::Max(0, MaxHighDetailActors - SeenActors.Num()));
        for (const FActorQuotaCandidate& Candidate : PromotionCandidates)
        {
            if (AllowedActors.Num() >= MaxHighDetailActors || PromotionsUsed >= PromotionCap)
            {
                break;
            }
            AllowedActors.Add(Candidate.Entity);
            ActorAssignedAtTime.Add(Candidate.Entity, Now);
            ++PromotionsUsed;
        }
        if (UBBBMonsterFrameSnapshotSubsystem::IsProfilingEnabled())
        {
            if (auto* Prof = World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>())
            {
                Prof->RecordCounters(CrowdQuery.GetNumMatchingEntities(), AllowedActors.Num(), PromotionsUsed, DemotionsCount,
                    Crowd->GetInstanceCount(), 0, 0, 0, 0, 0);
            }
        }

        // 第二遍按选出的名单显示 没分到独立模型的实体继续使用群体显示
        CrowdQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Chunk)
        {
            auto Levels = Chunk.GetMutableFragmentView<FMassRepresentationLODFragment>();
            auto Smoothing = Chunk.GetMutableFragmentView<FBBBMonsterPresentationSmoothingFragment>();
            const auto Actors = Chunk.GetFragmentView<FMassActorFragment>();
            const auto Networks = Chunk.GetFragmentView<FBBBMonsterNetworkFragment>();
            const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
            const auto States = Chunk.GetFragmentView<FBBBMonsterPresentationStateFragment>();
            const auto Variation = Chunk.GetFragmentView<FBBBMonsterVariationFragment>();
            const auto Hits = Chunk.GetFragmentView<FBBBMonsterHitReactionFragment>();
            for (int32 Index = 0; Index < Chunk.GetNumEntities(); ++Index)
            {
                auto& Level = Levels[Index];
                const auto Entity = Chunk.GetEntity(Index);
                if (!Networks[Index].Definition.IsValid() || (Level.LOD >= EMassLOD::Off
                    && (!bCrowdEnabled || (States[Index].State == EBBBMonsterBehavior::Dead && !Crowd->HasPresentation(Entity)))))
                {
                    Smoothing[Index].bFromCrowd = false;
                    continue;
                }
                const bool bUseCrowd = !AllowedActors.Contains(Entity);
                if (!bCrowdEnabled)
                {
                    Smoothing[Index].bFromCrowd = false;
                    if (bUseCrowd)
                    {
                        Restore.Emplace(Entity, Level);
                        Level.LOD = EMassLOD::Off;
                        Level.LODSignificance = float(EMassLOD::Off);
                    }
                    continue;
                }
                const auto& Definition = *Networks[Index].Definition;
                const auto* Settings = Definition.Presentation.Get();
                if (!Settings || !Settings->Gore || !Settings->Gore->Body)
                {
                    continue;
                }

                const bool bHasActor = Actors[Index].Get() != nullptr;
                const auto RecordFirstPresentation = [&](const TCHAR* Form)
                {
                    if (!Smoothing[Index].bPresented)
                    {
                        Smoothing[Index].bPresented = true;
                        if (bAudit)
                        {
                            UE_LOG(LogTemp, Display, TEXT("[BBBSpawnAudit] Presented=%d:%d Position=%s Form=%s"),
                                Entity.Index, Entity.SerialNumber, *Transforms[Index].GetTransform().GetLocation().ToCompactString(), Form);
                        }
                    }
                };
                if (bHasActor)
                {
                    RecordFirstPresentation(TEXT("Actor"));
                }
                if (!bUseCrowd && bHasActor)
                {
                    continue;
                }

                const auto& Transform = Transforms[Index].GetTransform();
                const auto& State = States[Index];
                const bool bCorpse = State.State == EBBBMonsterBehavior::Dead;

                const int32 Style = FMath::Min<int32>(Variation[Index].LocomotionStyle, 2);
                int32 Sequence = Style;
                const float Speed = State.Speed / FMath::Max(0.01f, Variation[Index].SpeedScale);
                if (State.State == EBBBMonsterBehavior::Patrol && Speed > 15.0f)
                {
                    Sequence = 3 + Style;
                }
                if (State.State == EBBBMonsterBehavior::Chase && Speed > 15.0f)
                {
                    const double RunThreshold = FMath::Lerp(Definition.WalkerChaseWalkSpeed[Style], Definition.RunSpeed[Style], 0.45);
                    Sequence = (Speed > RunThreshold ? 9 : 6) + Style;
                }
                const FTransform MeshTransform = Settings->MeshTransform * Transform;
                constexpr float CrowdFallSeconds = 0.55f;
                const float DeathProgress = bCorpse
                    ? FMath::Clamp((Now - State.StateEnteredTime) / CrowdFallSeconds, 0.0f, 1.0f)
                    : -1.0f;
                const auto& Hit = Hits[Index];
                const FVector DeathDirection = bCorpse && Hit.Serial != 0 && Hit.Age <= 0.75f && !Hit.Direction.ContainsNaN()
                    ? Hit.Direction : FVector::ZeroVector;
                FTransform Display;
                const bool bCrowdReady = Crowd->Present(Entity, *Settings->Gore->Body, MeshTransform, Sequence, Variation[Index].Seed,
                    DeathProgress, DeathDirection, Alpha, Display);
                if (bCrowdReady)
                {
                    RecordFirstPresentation(TEXT("Crowd"));
                    Smoothing[Index].DisplayTransform = Settings->MeshTransform.Inverse() * Display;
                    Smoothing[Index].bFromCrowd = true;
                }
                if (bUseCrowd && bHasActor && !bCrowdReady)
                {
                    Restore.Emplace(Entity, Level);
                    Level.LOD = EMassLOD::High;
                    Level.LODSignificance = float(EMassLOD::High);
                }
                else if (bUseCrowd && Level.LOD < EMassLOD::Off)
                {
                    Restore.Emplace(Entity, Level);
                    Level.LOD = EMassLOD::Off;
                    Level.LODSignificance = float(EMassLOD::Off);
                }
            }
        });
    }
    Super::Execute(EntityManager, Context);
    for (const auto& Entry : Restore)
    {
        if (EntityManager.IsEntityValid(Entry.Key))
        {
            EntityManager.GetFragmentDataChecked<FMassRepresentationLODFragment>(Entry.Key) = Entry.Value;
        }
    }
    Crowd->EndFrame();
    if (UBBBMonsterFrameSnapshotSubsystem::IsProfilingEnabled())
    {
        if (auto* Prof = World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>())
        {
            Prof->RecordCounters(-1, -1, 0, 0, Crowd->GetInstanceCount(), 0, 0, 0, 0, 0);
        }
    }
}
