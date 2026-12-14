#include "BBBMonsterFrameSnapshotSubsystem.h"

#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#include "RenderCore.h"

namespace
{
    TAutoConsoleVariable<int32> MonsterProfileCVar(TEXT("bbb.Monster.Profile"), 0,
        TEXT("开启僵尸每帧分阶段耗时与关键计数每秒汇总日志 0=关闭 1=开启"), ECVF_Default);
}

bool UBBBMonsterFrameSnapshotSubsystem::IsProfilingEnabled()
{
    return MonsterProfileCVar.GetValueOnAnyThread() > 0;
}

void UBBBMonsterFrameSnapshotSubsystem::BeginFrameCapture(UWorld& World, const float DeltaSeconds)
{
    check(IsInGameThread());
    if (IsProfilingEnabled())
    {
        FlushProfileIfDue(World, DeltaSeconds);
    }
    Snapshot.WorldTime = World.GetTimeSeconds();
    Snapshot.DeltaTime = FMath::Max(DeltaSeconds, 0.0f);
    ++Snapshot.FrameIndex;
    // 每帧重收一次玩家位置 断开连接或已经没有角色的玩家不会留在列表里
    Snapshot.PlayerLocations.Reset();
    for (auto It = World.GetPlayerControllerIterator(); It; ++It)
    {
        const APawn* Pawn = It->IsValid() ? It->Get()->GetPawn() : nullptr;
        if (IsValid(Pawn) && Pawn->CanBeDamaged())
        {
            Snapshot.PlayerLocations.Add(Pawn->GetActorLocation());
        }
    }
    Snapshot.bValid = true;
}

void UBBBMonsterFrameSnapshotSubsystem::RecordSlotMs(const EBBBMonsterProfileSlot Slot, const double Milliseconds)
{
    FScopeLock Lock(&ProfileLock);
    const int32 Idx = static_cast<int32>(Slot);
    SlotMsSum[Idx] += Milliseconds;
    SlotMsMax[Idx] = FMath::Max(SlotMsMax[Idx], Milliseconds);
}

void UBBBMonsterFrameSnapshotSubsystem::RecordCounters(int32 InEntities, int32 InActors, int32 InActorPromotions, int32 InActorDemotions,
    int32 InCrowd, int32 InChaosGround, int32 InNavGround, int32 InNavInvalidations, int32 InNavRequests, int32 InStuck)
{
    FScopeLock Lock(&ProfileLock);
    if (InEntities >= 0) LastEntities = InEntities;
    if (InActors >= 0) LastActors = InActors;
    if (InActorPromotions > 0) ActorPromotionsSum += InActorPromotions;
    if (InActorDemotions > 0) ActorDemotionsSum += InActorDemotions;
    if (InCrowd >= 0) LastCrowd = InCrowd;
    if (InChaosGround > 0) ChaosGroundSum += InChaosGround;
    if (InNavGround > 0) NavGroundSum += InNavGround;
    if (InNavInvalidations > 0) NavInvalidationsSum += InNavInvalidations;
    if (InNavRequests > 0) NavRequestsSum += InNavRequests;
    if (InStuck > 0) StuckSum += InStuck;
}

void UBBBMonsterFrameSnapshotSubsystem::RecordAttackEvent(bool bStart, bool bHit, bool bMissRange, bool bMissAngle, bool bMissObstruct)
{
    FScopeLock Lock(&ProfileLock);
    if (bStart) ++AttackStartsSum;
    if (bHit) ++AttackHitsSum;
    if (bMissRange) ++AttackMissRangeSum;
    if (bMissAngle) ++AttackMissAngleSum;
    if (bMissObstruct) ++AttackMissObstructSum;
}

void UBBBMonsterFrameSnapshotSubsystem::RecordCombatTurnover(int32 InLive, int32 InKills, int32 InSpawns, int32 InPeers)
{
    FScopeLock Lock(&ProfileLock);
    if (InLive >= 0) LastLive = InLive;
    if (InKills > 0) KillsSum += InKills;
    if (InSpawns > 0) SpawnsSum += InSpawns;
    if (InPeers >= 0) LastPeers = InPeers;
}

void UBBBMonsterFrameSnapshotSubsystem::FlushProfileIfDue(UWorld& World, const float DeltaSeconds)
{
    const double NowReal = FPlatformTime::Seconds();
    if (ProfileWindowStart < 0.0)
    {
        ProfileWindowStart = NowReal;
    }
    const double FrameMs = DeltaSeconds * 1000.0;
    {
        FScopeLock Lock(&ProfileLock);
        ++ProfileFrames;
        FrameMsSum += FrameMs;
        FrameMsMax = FMath::Max(FrameMsMax, FrameMs);
    }
    if (NowReal - ProfileWindowStart < 1.0)
    {
        return;
    }
    FScopeLock Lock(&ProfileLock);
    const double Inv = 1.0 / FMath::Max(1, ProfileFrames);
    const auto Avg = [&](EBBBMonsterProfileSlot S) { return SlotMsSum[static_cast<int32>(S)] * Inv; };
    const auto Peak = [&](EBBBMonsterProfileSlot S) { return SlotMsMax[static_cast<int32>(S)]; };
    const double AvgFrame = FrameMsSum * Inv;
    const double GtMassAvg =
        Avg(EBBBMonsterProfileSlot::Snapshot) + Avg(EBBBMonsterProfileSlot::Spawn)
        + Avg(EBBBMonsterProfileSlot::Perception) + Avg(EBBBMonsterProfileSlot::Behavior)
        + Avg(EBBBMonsterProfileSlot::Navigation) + Avg(EBBBMonsterProfileSlot::Locomotion)
        + Avg(EBBBMonsterProfileSlot::Combat) + Avg(EBBBMonsterProfileSlot::Collision)
        + Avg(EBBBMonsterProfileSlot::Damage) + Avg(EBBBMonsterProfileSlot::Gore)
        + Avg(EBBBMonsterProfileSlot::HitReact) + Avg(EBBBMonsterProfileSlot::VisLOD)
        + Avg(EBBBMonsterProfileSlot::Visualization) + Avg(EBBBMonsterProfileSlot::Presentation)
        + Avg(EBBBMonsterProfileSlot::Network) + Avg(EBBBMonsterProfileSlot::Lifecycle);
    const double OffGtAvg = Avg(EBBBMonsterProfileSlot::Avoidance) + Avg(EBBBMonsterProfileSlot::PresState);
    const double EngineGtMs = FPlatformTime::ToMilliseconds(GGameThreadTime);
    const double EngineRtMs = FPlatformTime::ToMilliseconds(GRenderThreadTime);
    const double EngineGpuMs = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
    const double EngineRhiMs = FPlatformTime::ToMilliseconds(GRHIThreadTime);
    UE_LOG(LogTemp, Warning,
        TEXT("[BBBMonsterProfile] World=%s Net=%d Peers=%d Frames=%d FrameMs=%.2f(Max=%.2f) Unit[GT=%.2f RT=%.2f GPU=%.2f RHI=%.2f] GT_Mass=%.2f OffGT=%.2f | Ent=%d Live=%d Kills=%d Spawns=%d Act=%d(P=%d/D=%d) Crowd=%d Chaos=%.1f/f NavGnd=%.1f/f NavInv=%d NavReq=%d Stuck=%.1f/f | Spawn=%.2f(M=%.2f) Perc=%.2f Beh=%.2f Nav=%.2f(M=%.2f) Avoid=%.2f Loco=%.2f(M=%.2f) Comb=%.2f Coll=%.2f Dmg=%.2f Gore=%.2f HitR=%.2f VLOD=%.2f Vis=%.2f(M=%.2f) PState=%.2f Pres=%.2f(M=%.2f) Net=%.2f(M=%.2f) Life=%.2f"),
        *World.GetName(), static_cast<int32>(World.GetNetMode()), LastPeers, ProfileFrames, AvgFrame, FrameMsMax,
        EngineGtMs, EngineRtMs, EngineGpuMs, EngineRhiMs, GtMassAvg, OffGtAvg,
        LastEntities, LastLive, KillsSum, SpawnsSum, LastActors, ActorPromotionsSum, ActorDemotionsSum, LastCrowd,
        ChaosGroundSum * Inv, NavGroundSum * Inv, NavInvalidationsSum, NavRequestsSum, StuckSum * Inv,
        Avg(EBBBMonsterProfileSlot::Spawn), Peak(EBBBMonsterProfileSlot::Spawn),
        Avg(EBBBMonsterProfileSlot::Perception), Avg(EBBBMonsterProfileSlot::Behavior),
        Avg(EBBBMonsterProfileSlot::Navigation), Peak(EBBBMonsterProfileSlot::Navigation),
        Avg(EBBBMonsterProfileSlot::Avoidance),
        Avg(EBBBMonsterProfileSlot::Locomotion), Peak(EBBBMonsterProfileSlot::Locomotion),
        Avg(EBBBMonsterProfileSlot::Combat), Avg(EBBBMonsterProfileSlot::Collision),
        Avg(EBBBMonsterProfileSlot::Damage), Avg(EBBBMonsterProfileSlot::Gore), Avg(EBBBMonsterProfileSlot::HitReact),
        Avg(EBBBMonsterProfileSlot::VisLOD),
        Avg(EBBBMonsterProfileSlot::Visualization), Peak(EBBBMonsterProfileSlot::Visualization),
        Avg(EBBBMonsterProfileSlot::PresState),
        Avg(EBBBMonsterProfileSlot::Presentation), Peak(EBBBMonsterProfileSlot::Presentation),
        Avg(EBBBMonsterProfileSlot::Network), Peak(EBBBMonsterProfileSlot::Network),
        Avg(EBBBMonsterProfileSlot::Lifecycle));

    ProfileWindowStart = NowReal;
    ProfileFrames = 0;
    FrameMsSum = 0.0;
    FrameMsMax = 0.0;
    FMemory::Memzero(SlotMsSum, sizeof(SlotMsSum));
    FMemory::Memzero(SlotMsMax, sizeof(SlotMsMax));
    ActorPromotionsSum = 0;
    ActorDemotionsSum = 0;
    ChaosGroundSum = 0;
    NavGroundSum = 0;
    NavInvalidationsSum = 0;
    NavRequestsSum = 0;
    StuckSum = 0;
    AttackStartsSum = 0;
    AttackHitsSum = 0;
    AttackMissRangeSum = 0;
    AttackMissAngleSum = 0;
    AttackMissObstructSum = 0;
    KillsSum = 0;
    SpawnsSum = 0;
}

void UBBBMonsterFrameSnapshotSubsystem::EnsureDefinitionCached(const TWeakObjectPtr<UBBBMonsterDefinition>& DefinitionKey)
{
    check(IsInGameThread());
    if (!DefinitionKey.IsValid() || Snapshot.AnimationSampling.Contains(DefinitionKey))
    {
        return;
    }
    FBBBMonsterAnimationSamplingSnapshot Entry;
    if (const auto* Definition = DefinitionKey.Get(); Definition && Definition->Presentation)
    {
        Entry.Animation = Definition->Presentation->Animation;
        Entry.PatrolSpeed = Definition->PatrolSpeed;
        Entry.WalkSpeed = Definition->WalkSpeed;
        Entry.WalkerChaseWalkSpeed = Definition->WalkerChaseWalkSpeed;
        Entry.RunSpeed = Definition->RunSpeed;
        Entry.SprintSpeed = Definition->SprintSpeed;
        Entry.StalkStride = Definition->Presentation->SpecialAnimation.StalkStride;
        Entry.bValid = true;
    }
    Snapshot.AnimationSampling.Add(DefinitionKey, Entry);
}
