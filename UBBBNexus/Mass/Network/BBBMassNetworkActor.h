#pragma once

#include "GameFramework/Actor.h"
#include "MassEntityTypes.h"
#include "Mass/EntityHandle.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Network/BBBMonsterReplicationItem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Network/BBBMonsterStreamBatch.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Slime/Fragments/BBBSlimeFact.h"
#include "BBBMassNetworkActor.generated.h"

class ABBBMonsterStreamChannel;
struct FBBBMonsterStreamRecord;

/** 每个世界用这个对象收发 Mass 的变化 消息到达后按实例编号找到本机实体 */
UCLASS(NotBlueprintable)
class ABBB_EVAC_API ABBBMassNetworkActor final : public AActor
{
    GENERATED_BODY()

public:
    ABBBMassNetworkActor();
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    /** @param Reason	载体结束原因 @return 无 仅回收本载体在非权威端创建的镜像实体 */
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    /** @return 当前小怪快照的只读视图 */
    TConstArrayView<FBBBMonsterReplicationItem> ReadMonsterFacts() const
    {
        return Monsters;
    }

    /** @return 当前粘液复制快照的只读视图 */
    TConstArrayView<FBBBSlimeFact> ReadSlimeFacts() const
    {
        return Slimes;
    }

    /** @return 无 开始新一轮记录 接下来要标明哪些小怪还在场 */
    void BeginPublish();

    /**
     * @param InstanceId	要确认的小怪编号
     * @param Entity		这只小怪在本机的句柄
     * @param InOutSlot		上次记下的下标 失效时按编号查找后再更新
     * @return 无 本轮没发新状态也要记下它还在场
     */
    void MarkObservedBySlot(const FGuid& InstanceId, FMassEntityHandle Entity, int32& InOutSlot);

    /**
     * @param InstanceId	要查询的小怪编号
     * @param InOutSlot		先检查上次记下的下标 找到新位置时写回
     * @return 这只小怪已经发布的快照 找不到就返回空指针
     */
    const FBBBMonsterReplicationItem* FindPublishedMonsterBySlot(const FGuid& InstanceId, int32& InOutSlot) const;

    /** @param NetId	消息中的短编号 @return 对应的完整出生编号 查不到时编号无效 */
    FGuid FindInstanceId(uint16 NetId) const;

    /**
     * 同一只小怪的行动和累计伤害分别检查变化 这轮跳过行动也要检查伤害
     * @param State			小怪本轮的状态
     * @param Entity		本机实体句柄
     * @param Damage		按来源分别记录的累计伤害
     * @param bUpdateAction	本轮是否更新行动状态
     * @param InOutSlot		可选的缓存下标 找到对应位置后写回
     * @return 无
     */
    void Publish(FBBBMonsterReplicationItem&& State, FMassEntityHandle Entity,
        const TMap<int64, FBBBMonsterDamageTotals>& Damage, bool bUpdateAction, int32* InOutSlot = nullptr);

    /** @return 无 清理本轮没有再见到的小怪并更新各个连接要发送的内容 */
    void EndPublish();
    /** @param InstanceId	小怪的出生编号 @return 各订阅端都已满足死亡姿势和伤害的交付要求时才可回收 */
    bool CanRetireMonster(const FGuid& InstanceId) const;
    /** @param Record	收到的小怪记录 @return 已处理或可以跳过时为真 需要稍后再试时为假 */
    bool ReceiveMonsterRecord(const FBBBMonsterStreamRecord& Record);
    /**
     * @param InstanceId	这次伤害对应的小怪编号
     * @param Contribution	玩家上报的累计值
     * @return 无 找到实体后把有效记录交给 Mass 解析
     */
    void ReceivePlayerDamage(const FGuid& InstanceId, const FBBBMonsterDamageTotals& Contribution);
    /** @param States	当前世界的粘液列表 @return 无 房主用这份结果更新复制数据 */
    void PublishSlimes(const TArray<FBBBSlimeFact>& States);
    /** @param InstanceId	跨机器使用的出生编号 @return 本机对应的实体句柄 找不到时返回空句柄 */
    FMassEntityHandle FindEntity(const FGuid& InstanceId) const;

    /**
     * 已交接的结果无需重发 有更新时先存到待发送集合
     * @param InstanceId	目标小怪这一代的身份
     * @param Contribution	本机对该实例的累计贡献和最近一次受击结果
     * @return 这份结果是否已无需上报 排队等待发送时仍返回 false
     */
    bool ReportLocalDamage(const FGuid& InstanceId, const FBBBMonsterDamageTotals& Contribution);

    /** 将本帧排队的本地伤害一次上报 */
    void FlushPendingDamageReports();

private:
    UFUNCTION()
    void OnRep_Slimes();

    UPROPERTY(ReplicatedUsing = OnRep_Slimes)
    TArray<FBBBSlimeFact> Slimes;

    /** 当前快照的本机粘液身份映射 */
    TMap<FGuid, FMassEntityHandle> LocalSlimes;
    struct FPeerFrameOutput
    {
        FBBBMonsterStreamBatch ReliableBatch;
        TArray<FGuid, TInlineAllocator<32>> Forgotten;
        TArray<FGuid, TInlineAllocator<32>> Changed;
        TArray<FGuid, TInlineAllocator<32>> Born;
        TArray<FBBBMonsterStreamBatch, TInlineAllocator<2>> MotionBatches;
    };
    void BuildPeerFrame(ABBBMonsterStreamChannel& Channel, const FVector& View, const FVector& Forward, float Now, int32 MotionBudgetBytes,
        double RelevancyEnterDistSq, double RelevancyExitDistSq, FPeerFrameOutput& Out) const;
    uint16 AllocateNetId(const FGuid& InstanceId);
    void PublishReplay();
    void ReceiveReplay();
    void TickStreamReceive(UWorld* World, ELevelTick TickType, float DeltaSeconds);
    void ForgetMonster(const FGuid& InstanceId);

    /** 观察器生成的共享当前状态 */
    UPROPERTY(Transient)
    TArray<FBBBMonsterReplicationItem> Monsters;

    TMap<FGuid, FMassEntityHandle> LocalEntities;
    TMap<FGuid, int32> ReplicationIndices;
    TMap<uint16, FGuid> NetIdToGuid;
    TMap<FGuid, uint16> GuidToNetId;
    uint16 NextNetId = 1;
    /** 与 Monsters 一一对应的 Motion 编码槽位缓存（O(1) 数组直达，零 TMap 查找与拷贝） */
    TArray<TPair<uint32, FBBBMonsterEncodedRecord>> MotionWireSlots;
    /** 与 Monsters 一一对应的存活代际标记 替代每帧清空重建的 Observed TSet */
    TArray<uint32> ObservedGenerations;
    uint32 PublishGeneration = 0;
    TMap<FGuid, uint32> ReceivedRevisions;
    TMap<FGuid, TArray<uint64>> DamageRevisions;
    uint64 LatestDamageRevision = 0;
    TMap<TWeakObjectPtr<APlayerController>, TWeakObjectPtr<ABBBMonsterStreamChannel>> PeerChannels;
    TWeakObjectPtr<ABBBMonsterStreamChannel> LocalControl;
    TArray<TWeakObjectPtr<ABBBMonsterStreamChannel>> ReplayPages;
    TMap<TWeakObjectPtr<ABBBMonsterStreamChannel>, uint32> AppliedReplayPages;
    TMap<FGuid, double> ReplayMissingSince;
    uint32 ReplayRevision = 0;
    float NextReplayUpdateAt = 0.0f;
    TMap<FGuid, FBBBMonsterDamageTotals> SubmittedDamage;

    /** 同帧待上报的本地累计贡献 */
    TMap<FGuid, FBBBMonsterDamageTotals> PendingDamageReports;
    float NextUploadAt = 0.0f;
    int32 MaxReliablePayloadBytes = 0;
    int32 MaxMotionPayloadBytes = 0;
    FDelegateHandle ReceiveTickHandle;
};
