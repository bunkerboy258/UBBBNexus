#pragma once

#include "CoreMinimal.h"
#include "HAL/PlatformTime.h"
#include "Mass/ExternalSubsystemTraits.h"
#include "Subsystems/WorldSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"
#include <atomic>

#include "BBBMonsterFrameSnapshotSubsystem.generated.h"

class UBBBMonsterDefinition;

/** 僵尸各阶段轻量性能剖析槽位 */
enum class EBBBMonsterProfileSlot : uint8
{
    Snapshot = 0,
    Spawn,
    Perception,
    Behavior,
    Navigation,
    Avoidance,
    Locomotion,
    Combat,
    Collision,
    Damage,
    Gore,
    HitReact,
    VisLOD,
    Visualization,
    PresState,
    Presentation,
    Network,
    Lifecycle,
    Count
};

/** 工作线程计算动画进度时要用的采样参数 */
struct FBBBMonsterAnimationSamplingSnapshot
{
    FBBBMonsterAnimationPresentation Animation;
    FVector PatrolSpeed = FVector(35.0f);
    FVector WalkSpeed = FVector(100.0f);
    FVector WalkerChaseWalkSpeed = FVector(180.0f);
    FVector RunSpeed = FVector(300.0f);
    FVector SprintSpeed = FVector(500.0f);
    float StalkStride = 100.0f;
    bool bValid = false;
};

/** 游戏线程一次记下本帧的时间和玩家位置 后面的处理器读取同一份数据 */
struct FBBBMonsterFrameSnapshot
{
    using FDefinitionKey = TWeakObjectPtr<UBBBMonsterDefinition>;
    using FSamplingMap = TMap<FDefinitionKey, FBBBMonsterAnimationSamplingSnapshot, FDefaultSetAllocator,
        TWeakObjectPtrMapKeyFuncs<FDefinitionKey, FBBBMonsterAnimationSamplingSnapshot>>;

    float WorldTime = 0.0f;
    float DeltaTime = 0.0f;
    uint32 FrameIndex = 0;
    TArray<FVector, TInlineAllocator<16>> PlayerLocations;
    FSamplingMap AnimationSampling;
    bool bValid = false;
};

/** 为当前世界的小怪准备每帧共用的数据和动画采样参数 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterFrameSnapshotSubsystem final : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    /** @param WorldType	当前世界类型 @return 运行游戏或在编辑器里预览时都需要这份快照 */
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override
    {
        return WorldType == EWorldType::Game || WorldType == EWorldType::PIE
            || WorldType == EWorldType::Editor || WorldType == EWorldType::EditorPreview;
    }

    /**
     * @param World			小怪所在的世界
     * @param DeltaSeconds	本帧时长
     * @return 无 在游戏线程记录本帧的时间和玩家位置
     */
    void BeginFrameCapture(UWorld& World, float DeltaSeconds);

    /** @param DefinitionKey	小怪的配置 @return 无 在游戏线程准备动画采样参数 */
    void EnsureDefinitionCached(const TWeakObjectPtr<UBBBMonsterDefinition>& DefinitionKey);

    /** @return 本帧供处理器读取的快照 */
    const FBBBMonsterFrameSnapshot& GetSnapshot() const { return Snapshot; }

    /** @return 是否开启小怪各阶段的耗时统计 */
    static bool IsProfilingEnabled();

    /**
     * @param Slot			本次计时的阶段
     * @param Milliseconds	本次耗时的毫秒数
     * @return 无 累加这一阶段的耗时
     */
    void RecordSlotMs(EBBBMonsterProfileSlot Slot, double Milliseconds);

    /** 记录关键运行时指标（用于定位卡顿、Actor 换出、寻路失效与攻击命中率） */
    void RecordCounters(int32 InEntities, int32 InActors, int32 InActorPromotions, int32 InActorDemotions,
        int32 InCrowd, int32 InChaosGround, int32 InNavGround, int32 InNavInvalidations, int32 InNavRequests, int32 InStuck);
    void RecordAttackEvent(bool bStart, bool bHit, bool bMissRange, bool bMissAngle, bool bMissObstruct);
    void RecordCombatTurnover(int32 InLive, int32 InKills, int32 InSpawns, int32 InPeers);

private:
    void FlushProfileIfDue(UWorld& World, float DeltaSeconds);

    FBBBMonsterFrameSnapshot Snapshot;

    // 剖析累计器（仅 bbb.Monster.Profile > 0 时写入与输出）
    double ProfileWindowStart = -1.0;
    int32 ProfileFrames = 0;
    double FrameMsSum = 0.0;
    double FrameMsMax = 0.0;
    double SlotMsSum[static_cast<int32>(EBBBMonsterProfileSlot::Count)] = {};
    double SlotMsMax[static_cast<int32>(EBBBMonsterProfileSlot::Count)] = {};
    int32 LastEntities = 0;
    int32 LastActors = 0;
    int32 ActorPromotionsSum = 0;
    int32 ActorDemotionsSum = 0;
    int32 LastCrowd = 0;
    int32 ChaosGroundSum = 0;
    int32 NavGroundSum = 0;
    int32 NavInvalidationsSum = 0;
    int32 NavRequestsSum = 0;
    int32 StuckSum = 0;
    int32 AttackStartsSum = 0;
    int32 AttackHitsSum = 0;
    int32 AttackMissRangeSum = 0;
    int32 AttackMissAngleSum = 0;
    int32 AttackMissObstructSum = 0;
    int32 LastLive = 0;
    int32 KillsSum = 0;
    int32 SpawnsSum = 0;
    int32 LastPeers = 0;
    FCriticalSection ProfileLock;
};

/** 进入这段代码时记下时间 离开时统计耗时 没开启统计就跳过 */
struct FBBBMonsterProfileScope
{
    UBBBMonsterFrameSnapshotSubsystem* Subsystem = nullptr;
    EBBBMonsterProfileSlot Slot = EBBBMonsterProfileSlot::Snapshot;
    double StartSeconds = 0.0;

    FBBBMonsterProfileScope(UWorld* World, EBBBMonsterProfileSlot InSlot)
        : Slot(InSlot)
    {
        if (World && UBBBMonsterFrameSnapshotSubsystem::IsProfilingEnabled())
        {
            Subsystem = World->GetSubsystem<UBBBMonsterFrameSnapshotSubsystem>();
            if (Subsystem)
            {
                StartSeconds = FPlatformTime::Seconds();
            }
        }
    }

    ~FBBBMonsterProfileScope()
    {
        if (Subsystem)
        {
            Subsystem->RecordSlotMs(Slot, (FPlatformTime::Seconds() - StartSeconds) * 1000.0);
        }
    }
};

template<>
struct TMassExternalSubsystemTraits<UBBBMonsterFrameSnapshotSubsystem> final
{
    enum
    {
        GameThreadOnly = false,
        ThreadSafeWrite = false
    };
};
