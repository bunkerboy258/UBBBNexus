#include "BBBWork/UBBBNexus/Mass/Network/BBBMassNetworkActor.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "MassSpawnerSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Network/BBBMonsterStreamChannel.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Input/RemoteMessage/Health/FBBBMonsterDamageTotalsRemoteMessagePacket.h"
#include "Async/ParallelFor.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "EngineUtils.h"
#include "ProfilingDebugging/CountersTrace.h"
#include "HAL/IConsoleManager.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterSpawnPreparationSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Input/AuthorityFact/Network/FBBBMonsterStateAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Slime/Input/AuthorityFact/Network/FBBBSlimeStateAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Slime/Presentation/BBBSlimePresentationActor.h"

namespace
{
    TAutoConsoleVariable<int32> MonsterNetPressureCount(TEXT("bbb.Monster.Network.PressureCount"), 320,
        TEXT("达到此同步数量才按距离移除玩家身后的远端镜像"), ECVF_Default);

    bool OutsidePeerView(const FVector& View, const FVector& Forward, const FVector& Position, double RadiusSq)
    {
        const FVector Offset = Position - View;
        return RadiusSq > 0.0 && Offset.SizeSquared() > RadiusSq && FVector::DotProduct(Offset, Forward) < -150.0;
    }

    TAutoConsoleVariable<float> MonsterNetRelevancyEnterDistance(TEXT("bbb.Monster.Network.RelevancyEnterDistance"), 12000.0f,
        TEXT("单客机进入网络同步相关性距离(cm)，<=0 表示关闭按距离裁剪"), ECVF_Default);
    TAutoConsoleVariable<float> MonsterNetRelevancyExitDistance(TEXT("bbb.Monster.Network.RelevancyExitDistance"), 14000.0f,
        TEXT("单客机退出网络同步相关性距离(cm)，带迟滞防边界反复 Birth/Forget 抖动"), ECVF_Default);
}

TRACE_DECLARE_INT_COUNTER(BBBMonsterReliablePayloadBytes, TEXT("BBBMonster/MaxReliablePayloadBytes"));
TRACE_DECLARE_INT_COUNTER(BBBMonsterMotionPayloadBytes, TEXT("BBBMonster/MaxMotionPayloadBytes"));
TRACE_DECLARE_INT_COUNTER(BBBMonsterStreamPeers, TEXT("BBBMonster/StreamPeers"));

ABBBMassNetworkActor::ABBBMassNetworkActor()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;
    bAlwaysRelevant = true;
    SetNetUpdateFrequency(10.0f);
}

void ABBBMassNetworkActor::BeginPlay()
{
    Super::BeginPlay();
    ReceiveTickHandle = FWorldDelegates::OnWorldPreActorTick.AddUObject(this, &ABBBMassNetworkActor::TickStreamReceive);
}

void ABBBMassNetworkActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ABBBMassNetworkActor, Slimes);
}

void ABBBMassNetworkActor::EndPlay(const EEndPlayReason::Type Reason)
{
    FWorldDelegates::OnWorldPreActorTick.Remove(ReceiveTickHandle);
    // 回放跳转时网络对象会重新创建 先回收它在本机创建的镜像以免留下两份
    if (!HasAuthority() && GetWorld() && !GetWorld()->bIsTearingDown)
    {
        UBBBMassSubsystem* Mass = GetWorld()->GetSubsystem<UBBBMassSubsystem>();
        UMassEntitySubsystem* Entities = GetWorld()->GetSubsystem<UMassEntitySubsystem>();
        if (Mass && Entities)
        {
            for (const auto& Pair : LocalEntities)
            {
                Mass->DestroyEntity(Pair.Value);
            }
            const auto& Manager = Entities->GetEntityManager();
            for (const auto& Pair : LocalSlimes)
            {
                if (Manager.IsEntityValid(Pair.Value))
                {
                    const auto* State = Manager.GetFragmentDataPtr<FBBBSlimeFragment>(Pair.Value);
                    if (State && State->Presentation.IsValid())
                    {
                        State->Presentation->Destroy();
                    }
                    Mass->DestroyEntity(Pair.Value);
                }
            }
        }
    }
    LocalEntities.Reset();
    LocalSlimes.Reset();
    NetIdToGuid.Reset();
    GuidToNetId.Reset();
    MotionWireSlots.Reset();
    ObservedGenerations.Reset();
    Super::EndPlay(Reason);
}

void ABBBMassNetworkActor::PublishSlimes(const TArray<FBBBSlimeFact>& States)
{
    if (HasAuthority() && ensureMsgf(States.Num() <= 128, TEXT("粘液当前快照超过世界上限")))
    {
        Slimes = States;
    }
}

void ABBBMassNetworkActor::OnRep_Slimes()
{
    auto* Mass = GetWorld()->GetSubsystem<UBBBMassSubsystem>();
    auto* Entities = GetWorld()->GetSubsystem<UMassEntitySubsystem>();
    if (!Mass || !Entities)
    {
        return;
    }
    auto& Manager = Entities->GetMutableEntityManager();
    TSet<FGuid> Present;
    const auto* GameState = GetWorld()->GetGameState();
    const double ServerTime = GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    for (const auto& Fact : Slimes)
    {
        if (!Fact.IsValid())
        {
            continue;
        }
        Present.Add(Fact.InstanceId);
        auto& Entity = LocalSlimes.FindOrAdd(Fact.InstanceId);
        if (!Manager.IsEntityValid(Entity))
        {
            Entity = Mass->CreateEntity(*Fact.Definition->EntityConfig);
        }
        if (Entity.IsSet())
        {
            FBBBSlimeStateAuthorityFactPacket Packet;
            Packet.Fact = Fact;
            Packet.Fact.EndsAt = GetWorld()->GetTimeSeconds() + FMath::Max(0.0, Fact.EndsAt - ServerTime);
            Mass->SubmitInput(Entity, MoveTemp(Packet));
        }
    }
    for (auto It = LocalSlimes.CreateIterator(); It; ++It)
    {
        if (!Present.Contains(It.Key()))
        {
            if (Manager.IsEntityValid(It.Value()))
            {
                if (const auto* State = Manager.GetFragmentDataPtr<FBBBSlimeFragment>(It.Value()); State && State->Presentation.IsValid())
                {
                    State->Presentation->Destroy();
                }
                Mass->DestroyEntity(It.Value());
            }
            It.RemoveCurrent();
        }
    }
}


void ABBBMassNetworkActor::BeginPublish()
{
    ++PublishGeneration;
    if (PublishGeneration == 0)
    {
        PublishGeneration = 1;
        for (uint32& Gen : ObservedGenerations)
        {
            Gen = 0;
        }
    }
}

void ABBBMassNetworkActor::MarkObservedBySlot(const FGuid& InstanceId, FMassEntityHandle Entity, int32& InOutSlot)
{
    if (Monsters.IsValidIndex(InOutSlot) && Monsters[InOutSlot].InstanceId == InstanceId)
    {
        ObservedGenerations[InOutSlot] = PublishGeneration;
        return;
    }
    if (const int32* Index = ReplicationIndices.Find(InstanceId); Index && Monsters.IsValidIndex(*Index))
    {
        InOutSlot = *Index;
        ObservedGenerations[*Index] = PublishGeneration;
        LocalEntities.Add(InstanceId, Entity);
    }
}

const FBBBMonsterReplicationItem* ABBBMassNetworkActor::FindPublishedMonsterBySlot(const FGuid& InstanceId, int32& InOutSlot) const
{
    if (Monsters.IsValidIndex(InOutSlot) && Monsters[InOutSlot].InstanceId == InstanceId)
    {
        return &Monsters[InOutSlot];
    }
    if (const int32* Index = ReplicationIndices.Find(InstanceId); Index && Monsters.IsValidIndex(*Index))
    {
        InOutSlot = *Index;
        return &Monsters[*Index];
    }
    InOutSlot = INDEX_NONE;
    return nullptr;
}

FGuid ABBBMassNetworkActor::FindInstanceId(uint16 NetId) const
{
    return NetId != 0 ? NetIdToGuid.FindRef(NetId) : FGuid();
}

uint16 ABBBMassNetworkActor::AllocateNetId(const FGuid& InstanceId)
{
    if (const uint16* Existing = GuidToNetId.Find(InstanceId))
    {
        return *Existing;
    }
    for (int32 Attempt = 0; Attempt < 65535; ++Attempt)
    {
        const uint16 Candidate = NextNetId == 0 ? 1 : NextNetId;
        NextNetId = Candidate == MAX_uint16 ? 1 : static_cast<uint16>(Candidate + 1);
        if (!NetIdToGuid.Contains(Candidate))
        {
            NetIdToGuid.Add(Candidate, InstanceId);
            GuidToNetId.Add(InstanceId, Candidate);
            return Candidate;
        }
    }
    return 0;
}

void ABBBMassNetworkActor::Publish(FBBBMonsterReplicationItem&& State, FMassEntityHandle Entity,
    const TMap<int64, FBBBMonsterDamageTotals>& Damage, bool bUpdateAction, int32* InOutSlot)
{
    const FGuid Id = State.InstanceId;
    int32 SlotIndex = INDEX_NONE;
    // 先试上次记住的位置 数组整理后可能换了对象 所以还得核对实例编号
    if (InOutSlot && Monsters.IsValidIndex(*InOutSlot) && Monsters[*InOutSlot].InstanceId == Id)
    {
        SlotIndex = *InOutSlot;
    }
    else if (const int32* Found = ReplicationIndices.Find(Id); Found && Monsters.IsValidIndex(*Found))
    {
        SlotIndex = *Found;
    }

    if (SlotIndex == INDEX_NONE)
    {
        SlotIndex = Monsters.AddDefaulted();
        ObservedGenerations.Add(PublishGeneration);
        MotionWireSlots.AddDefaulted();
        ReplicationIndices.Add(Id, SlotIndex);
        LocalEntities.Add(Id, Entity);
        Monsters[SlotIndex].NetId = AllocateNetId(Id);
        bUpdateAction = true;
    }
    else
    {
        ObservedGenerations[SlotIndex] = PublishGeneration;
    }
    if (InOutSlot)
    {
        *InOutSlot = SlotIndex;
    }

    auto& Existing = Monsters[SlotIndex];
    const uint16 AssignedNetId = Existing.NetId != 0 ? Existing.NetId : AllocateNetId(Id);
    Existing.NetId = AssignedNetId;
    State.NetId = AssignedNetId;
    const bool bActionChanged = Existing.InstanceId != Id || Existing.Behavior != State.Behavior
        || Existing.Traversal.Serial != State.Traversal.Serial || Existing.Traversal.Kind != State.Traversal.Kind
        || Existing.Special.Serial != State.Special.Serial || Existing.Special.Phase != State.Special.Phase
        || Existing.ActionId != State.ActionId || Existing.StateEnteredTime != State.StateEnteredTime
        || Existing.CrawlStartedAt != State.CrawlStartedAt || FMemory::Memcmp(Existing.DismembermentPresets,
            State.DismembermentPresets, sizeof(State.DismembermentPresets)) != 0
        || (bUpdateAction && (!Existing.Location.Equals(State.Location, 0.5f)
            || !Existing.Rotation.Equals(State.Rotation, 0.25f) || !Existing.Velocity.Equals(State.Velocity, 1.0f)));
    const bool bDamageChanged = Damage.Num() != Existing.Contributions.Num()
        || Existing.Contributions.ContainsByPredicate([&Damage](const FBBBMonsterDamageTotals& Value)
        {
            const auto* Latest = Damage.Find(Value.WriterKey());
            return !Latest || !(*Latest == Value);
        });

    if (bDamageChanged)
    {
        auto& Versions = DamageRevisions.FindOrAdd(Id);
        TArray<FBBBMonsterDamageTotals> Values;
        Values.Reserve(Damage.Num());
        for (const auto& Pair : Damage)
        {
            Values.Add(Pair.Value);
        }
        Values.Sort([](const auto& L, const auto& R) { return L.WriterKey() < R.WriterKey(); });

        TArray<uint64> NewVersions;
        NewVersions.Reserve(Values.Num());
        int32 Old = 0;
        for (const auto& Value : Values)
        {
            while (Existing.Contributions.IsValidIndex(Old) && Existing.Contributions[Old].WriterKey() < Value.WriterKey())
            {
                ++Old;
            }
            const bool bSame = Existing.Contributions.IsValidIndex(Old) && Existing.Contributions[Old] == Value;
            NewVersions.Add(bSame && Versions.IsValidIndex(Old) ? Versions[Old] : ++LatestDamageRevision);
        }
        Existing.Contributions = MoveTemp(Values);
        Versions = MoveTemp(NewVersions);
    }

    if (bActionChanged)
    {
        State.Revision = Existing.Revision + 1;
        State.Contributions = MoveTemp(Existing.Contributions);
        Existing = MoveTemp(State);
    }
}

namespace
{
    using ERecord = FBBBMonsterStreamRecord::EKind;

    FBBBMonsterStreamRecord MakeActionRecord(const FBBBMonsterReplicationItem& State, ERecord Kind,
        const UBBBMonsterSpawnPreparationSubsystem* Preparation = nullptr)
    {
        FBBBMonsterStreamRecord Record;
        Record.Kind = Kind;
        Record.Action.InstanceId = State.InstanceId;
        Record.Action.NetId = State.NetId;
        Record.Action.BirthSeed = State.BirthSeed;
        Record.Action.Revision = State.Revision;
        Record.Action.Traversal = State.Traversal;
        Record.Action.Special = State.Special;
        FMemory::Memcpy(Record.Action.DismembermentPresets, State.DismembermentPresets, sizeof(State.DismembermentPresets));
        Record.Action.Location = State.Location;
        Record.Action.Rotation = State.Rotation;
        Record.Action.Velocity = State.Velocity;
        Record.Action.Behavior = State.Behavior;
        Record.Action.ActionId = State.ActionId;
        Record.Action.StateEnteredTime = State.StateEnteredTime;
        Record.Action.CrawlStartedAt = State.CrawlStartedAt;
        if (Kind == ERecord::Birth)
        {
            const int32 TypeIndex = (Preparation && State.Definition)
                ? Preparation->FindTypeIndex(*State.Definition) : INDEX_NONE;
            Record.MonsterTypeIndex = (TypeIndex >= 0 && TypeIndex < MAX_uint8)
                ? static_cast<uint8>(TypeIndex) : MAX_uint8;
        }
        return Record;
    }

    FBBBMonsterStreamRecord MakeDamageRecord(const FGuid& Id, uint16 NetId, const FBBBMonsterDamageTotals& Damage, bool bInitial)
    {
        FBBBMonsterStreamRecord Record;
        Record.Kind = bInitial ? ERecord::InitialDamage : ERecord::Damage;
        Record.Action.InstanceId = Id;
        Record.Action.NetId = NetId;
        Record.Damage = Damage;
        return Record;
    }

    ABBBMonsterStreamChannel* SpawnStream(UWorld& World, APlayerController* Controller, bool bReplay)
    {
        FActorSpawnParameters Params;
        Params.Owner = Controller;
        Params.bDeferConstruction = true;
        if (auto* Channel = World.SpawnActor<ABBBMonsterStreamChannel>(ABBBMonsterStreamChannel::StaticClass(),
            FTransform::Identity, Params))
        {
            if (bReplay)
            {
                Channel->SetNetDriverName(NAME_DemoNetDriver);
                Channel->bOnlyRelevantToOwner = false;
                Channel->bAlwaysRelevant = true;
                Channel->bRelevantForNetworkReplays = true;
            }
            Channel->FinishSpawning(FTransform::Identity);
            return Channel;
        }
        return nullptr;
    }
}

void ABBBMassNetworkActor::EndPublish()
{
    for (int32 Index = Monsters.Num() - 1; Index >= 0; --Index)
    {
        if (ObservedGenerations[Index] != PublishGeneration)
        {
            const FGuid Id = Monsters[Index].InstanceId;
            LocalEntities.Remove(Id);
            ReplicationIndices.Remove(Id);
            DamageRevisions.Remove(Id);
            uint16 RemovedNetId = 0;
            if (GuidToNetId.RemoveAndCopyValue(Id, RemovedNetId))
            {
                NetIdToGuid.Remove(RemovedNetId);
            }
            Monsters.RemoveAtSwap(Index, 1, EAllowShrinking::No);
            ObservedGenerations.RemoveAtSwap(Index, 1, EAllowShrinking::No);
            MotionWireSlots.RemoveAtSwap(Index, 1, EAllowShrinking::No);
            if (Monsters.IsValidIndex(Index))
            {
                ReplicationIndices.Add(Monsters[Index].InstanceId, Index);
            }
        }
    }

    UWorld& World = *GetWorld();
    const float Now = World.GetTimeSeconds();
    for (auto It = PeerChannels.CreateIterator(); It; ++It)
    {
        const auto* Controller = It.Key().Get();
        if (!Controller || !Controller->GetNetConnection() || Controller->GetNetConnection()->GetConnectionState() != USOCK_Open)
        {
            if (auto* Channel = It.Value().Get())
            {
                if (auto* Motion = Channel->MotionChannel.Get())
                {
                    Motion->Destroy();
                }
                Channel->Destroy();
            }
            It.RemoveCurrent();
        }
    }

    struct FPeerJob
    {
        ABBBMonsterStreamChannel* Channel = nullptr;
        FVector View = FVector::ZeroVector;
        FVector Forward = FVector::ForwardVector;
        int32 MotionBudgetBytes = 0;
        FPeerFrameOutput Output;
    };
    TArray<FPeerJob, TInlineAllocator<8>> ReadyPeers;
    for (auto It = World.GetPlayerControllerIterator(); It; ++It)
    {
        auto* Controller = It->Get();
        auto* Connection = Controller ? Controller->GetNetConnection() : nullptr;
        if (!Connection || Connection->GetConnectionState() != USOCK_Open)
        {
            continue;
        }
        auto& Peer = PeerChannels.FindOrAdd(Controller);
        if (!Peer.IsValid())
        {
            Peer = SpawnStream(World, Controller, false);
            if (auto* Channel = Peer.Get())
            {
                Channel->SetControl();
                Channel->MotionChannel = SpawnStream(World, Controller, false);
                // 给新通道错开发送起点 避免所有玩家都挤在同一帧打包
                Channel->NextSendTime = Now + static_cast<float>(PeerChannels.Num() % 4) * 0.016f;
            }
        }
        if (auto* Channel = Peer.Get(); Channel && Now >= Channel->NextSendTime && Connection->IsNetReady())
        {
            Channel->NextSendTime = Now + (PeerChannels.Num() >= 5 ? 0.080f : 0.066f);
            FVector View;
            FRotator Rotation;
            Controller->GetPlayerViewPoint(View, Rotation);
            constexpr int32 MotionRpcEnvelopeBytes = 16;
            const int32 MotionBudgetBytes = FMath::Min(FBBBMonsterStreamBatch::MotionBytes,
                Connection->GetMaxSingleBunchSizeBits() / 8 - MotionRpcEnvelopeBytes);
            FPeerJob& Job = ReadyPeers.AddDefaulted_GetRef();
            Job.Channel = Channel;
            Job.View = View;
            Job.Forward = Rotation.Vector();
            Job.MotionBudgetBytes = MotionBudgetBytes;
        }
    }

    if (!ReadyPeers.IsEmpty())
    {
        const float EnterDistance = Monsters.Num() >= FMath::Max(1, MonsterNetPressureCount.GetValueOnGameThread())
            ? MonsterNetRelevancyEnterDistance.GetValueOnGameThread() : 0.0f;
        const double RelevancyEnterDistSq = EnterDistance > 0.0f
            ? FMath::Square(static_cast<double>(EnterDistance)) : 0.0;
        const double RelevancyExitDistSq = EnterDistance > 0.0f
            ? FMath::Square(static_cast<double>(FMath::Max(MonsterNetRelevancyExitDistance.GetValueOnGameThread(), EnterDistance + 1000.0f)))
            : 0.0;

        // 多个玩家可能同时看见同一只小怪 变化的记录尽量只编码一次
        TArray<int32, TInlineAllocator<256>> DirtyMotionIndices;
        for (int32 Index = 0; Index < Monsters.Num(); ++Index)
        {
            const auto& State = Monsters[Index];
            const auto& Cached = MotionWireSlots[Index];
            if (Cached.Key == State.Revision && Cached.Value.IsValid())
            {
                continue;
            }
            if (RelevancyExitDistSq > 0.0)
            {
                bool bRelevantToAnyPeer = false;
                for (const auto& Job : ReadyPeers)
                {
                    if (!OutsidePeerView(Job.View, Job.Forward, State.Location, RelevancyExitDistSq))
                    {
                        bRelevantToAnyPeer = true;
                        break;
                    }
                }
                if (!bRelevantToAnyPeer)
                {
                    continue;
                }
            }
            DirtyMotionIndices.Add(Index);
        }
        if (!DirtyMotionIndices.IsEmpty())
        {
            ParallelFor(DirtyMotionIndices.Num(), [&](int32 Slot)
            {
                const int32 MonsterIdx = DirtyMotionIndices[Slot];
                const auto& State = Monsters[MonsterIdx];
                FBBBMonsterStreamRecord Record = MakeActionRecord(State, ERecord::Motion);
                FBBBMonsterStreamBatch::EncodeRecord(Record, MotionWireSlots[MonsterIdx].Value);
                MotionWireSlots[MonsterIdx].Key = State.Revision;
            });
        }

        // 各个连接按自己的视角挑选要发的记录 并行整理完再回到游戏线程发送
        ParallelFor(ReadyPeers.Num(), [&](int32 PeerIndex)
        {
            auto& Job = ReadyPeers[PeerIndex];
            BuildPeerFrame(*Job.Channel, Job.View, Job.Forward, Now, Job.MotionBudgetBytes,
                RelevancyEnterDistSq, RelevancyExitDistSq, Job.Output);
        });

        for (auto& Job : ReadyPeers)
        {
            auto& Channel = *Job.Channel;
            auto& Out = Job.Output;
            if (!Out.ReliableBatch.IsEmpty())
            {
                MaxReliablePayloadBytes = FMath::Max(MaxReliablePayloadBytes, (Out.ReliableBatch.PayloadBits + 7) / 8);
                TRACE_COUNTER_SET(BBBMonsterReliablePayloadBytes, MaxReliablePayloadBytes);
                const uint32 Sequence = Channel.SendReliable(Out.ReliableBatch);
                for (const auto& Id : Out.Born)
                {
                    auto& Subscription = Channel.Subscriptions.FindChecked(Id);
                    Subscription.BirthSequence = Sequence;
                    Subscription.DeliverySequence = Sequence;
                }
                for (const auto& Id : Out.Changed)
                {
                    Channel.Subscriptions.FindChecked(Id).DeliverySequence = Sequence;
                }
                for (const auto& Id : Out.Forgotten)
                {
                    Channel.Subscriptions.Remove(Id);
                }
            }
            if (auto* Motion = Channel.MotionChannel.Get())
            {
                for (auto& MotionBatch : Out.MotionBatches)
                {
                    MaxMotionPayloadBytes = FMath::Max(MaxMotionPayloadBytes, (MotionBatch.PayloadBits + 7) / 8);
                    TRACE_COUNTER_SET(BBBMonsterMotionPayloadBytes, MaxMotionPayloadBytes);
                    Motion->ClientReceiveMotion(MotionBatch);
                }
            }
        }
    }

    if (World.IsRecordingReplay() && Now >= NextReplayUpdateAt)
    {
        NextReplayUpdateAt = Now + 0.1f;
        PublishReplay();
    }
    if (!World.IsRecordingReplay() && !ReplayPages.IsEmpty())
    {
        for (const auto& Page : ReplayPages)
        {
            if (auto* Channel = Page.Get())
            {
                Channel->Destroy();
            }
        }
        ReplayPages.Reset();
    }
    TRACE_COUNTER_SET(BBBMonsterStreamPeers, PeerChannels.Num());
}

void ABBBMassNetworkActor::BuildPeerFrame(ABBBMonsterStreamChannel& Channel, const FVector& View, const FVector& Forward, float Now, int32 MotionBudgetBytes,
    double RelevancyEnterDistSq, double RelevancyExitDistSq, FPeerFrameOutput& Out) const
{
    TRACE_CPUPROFILER_EVENT_SCOPE(BBBMonsterSendPeerFrame);
    TSet<FGuid, DefaultKeyFuncs<FGuid>, TInlineSetAllocator<32>> ForgottenSet;
    if (Channel.CanSendReliable())
    {
        auto& Batch = Out.ReliableBatch;
        for (const auto& Pair : Channel.Subscriptions)
        {
            const int32* MonsterIdx = ReplicationIndices.Find(Pair.Key);
            const bool bOutOfRange = MonsterIdx && OutsidePeerView(View, Forward, Monsters[*MonsterIdx].Location, RelevancyExitDistSq);
            if (!MonsterIdx || bOutOfRange)
            {
                FBBBMonsterStreamRecord Record;
                Record.Kind = ERecord::Forget;
                Record.Action.InstanceId = Pair.Key;
                Record.Action.NetId = Pair.Value.NetId;
                if (!Batch.TryAdd(MoveTemp(Record), FBBBMonsterStreamBatch::ReliableBytes))
                {
                    break;
                }
                Out.Forgotten.Add(Pair.Key);
                ForgottenSet.Add(Pair.Key);
            }
        }

        TArray<int32, TInlineAllocator<256>> Work;
        for (int32 Offset = 0; Offset < Monsters.Num(); ++Offset)
        {
            const int32 Index = (Channel.ReliableCursor + Offset) % Monsters.Num();
            const auto& State = Monsters[Index];
            if (ForgottenSet.Contains(State.InstanceId))
            {
                continue;
            }
            const auto* Subscription = Channel.Subscriptions.Find(State.InstanceId);
            if (!Subscription)
            {
                // 暂时离得太远就不为这个玩家创建镜像 靠近后再发当时的完整状态
                if (OutsidePeerView(View, Forward, State.Location, RelevancyEnterDistSq))
                {
                    continue;
                }
                Work.Add(Index);
                continue;
            }
            const auto* Versions = DamageRevisions.Find(State.InstanceId);
            if ((State.Behavior == EBBBMonsterBehavior::Dead && !Subscription->bSentDeathPose)
                || (Versions && Versions->ContainsByPredicate([Subscription](uint64 Version)
                { return Version > Subscription->DamageRevision; })))
            {
                Work.Add(Index);
            }
        }
        const auto Priority = [&](int32 Index)
        {
            const auto& State = Monsters[Index];
            const auto* Subscription = Channel.Subscriptions.Find(State.InstanceId);
            if (Subscription && State.Behavior == EBBBMonsterBehavior::Dead)
            {
                return 0;
            }
            const double Distance = FVector::DistSquared(View, State.Location);
            if (Distance <= FMath::Square(2500.0))
            {
                return 1;
            }
            return Distance <= FMath::Square(10000.0) ? 2 : 3;
        };
        const bool bPrioritized = (++Channel.ReliableFrames % 4) != 0;
        if (bPrioritized)
        {
            Work.StableSort([&Priority](int32 L, int32 R) { return Priority(L) < Priority(R); });
        }

        const auto* Preparation = GetWorld() ? GetWorld()->GetSubsystem<UBBBMonsterSpawnPreparationSubsystem>() : nullptr;
        int32 Processed = 0;
        for (const int32 Index : Work)
        {
            const auto& State = Monsters[Index];
            const FGuid Id = State.InstanceId;
            auto* Subscription = Channel.Subscriptions.Find(Id);
            if (!Subscription)
            {
                const auto BirthRecord = MakeActionRecord(State, ERecord::Birth, Preparation);
                if (BirthRecord.MonsterTypeIndex == MAX_uint8)
                {
                    continue;
                }
                if (!Batch.TryAdd(BirthRecord, FBBBMonsterStreamBatch::ReliableBytes))
                {
                    break;
                }
                Subscription = &Channel.Subscriptions.Add(Id);
                Subscription->NetId = State.NetId;
                Subscription->InitialDamageThrough = LatestDamageRevision;
                Out.Born.Add(Id);
            }

            if (const auto* Versions = DamageRevisions.Find(Id))
            {
                TArray<int32, TInlineAllocator<16>> Dirty;
                for (int32 Part = 0; Part < Versions->Num(); ++Part)
                {
                    if ((*Versions)[Part] > Subscription->DamageRevision)
                    {
                        Dirty.Add(Part);
                    }
                }
                Dirty.Sort([Versions](int32 L, int32 R) { return (*Versions)[L] < (*Versions)[R]; });
                bool bBatchFull = false;
                for (const int32 Part : Dirty)
                {
                    const uint64 Revision = (*Versions)[Part];
                    const bool bInitial = Revision <= Subscription->InitialDamageThrough;
                    if (!Batch.TryAdd(MakeDamageRecord(Id, State.NetId, State.Contributions[Part], bInitial),
                        FBBBMonsterStreamBatch::ReliableBytes))
                    {
                        bBatchFull = true;
                        break;
                    }
                    Subscription->DamageRevision = Revision;
                    Out.Changed.AddUnique(Id);
                }
                if (bBatchFull)
                {
                    break;
                }
            }
            if (State.Behavior == EBBBMonsterBehavior::Dead && !Subscription->bSentDeathPose)
            {
                const auto& CachedMotion = MotionWireSlots[Index];
                const bool bAddedDeathPose = (CachedMotion.Key == State.Revision && CachedMotion.Value.IsValid())
                    ? Batch.TryAddEncoded(CachedMotion.Value, FBBBMonsterStreamBatch::ReliableBytes)
                    : Batch.TryAdd(MakeActionRecord(State, ERecord::Motion), FBBBMonsterStreamBatch::ReliableBytes);
                if (!bAddedDeathPose)
                {
                    break;
                }
                Subscription->bSentDeathPose = true;
                Out.Changed.AddUnique(Id);
            }
            ++Processed;
        }
        if (!Monsters.IsEmpty() && Processed > 0)
        {
            Channel.ReliableCursor = (Channel.ReliableCursor + Processed) % Monsters.Num();
        }
    }

    if (!Channel.MotionChannel.IsValid() || MotionBudgetBytes <= 0 || Monsters.IsEmpty())
    {
        return;
    }
    for (int32 Page = 0; Page < 2; ++Page)
    {
        FBBBMonsterStreamBatch Batch;
        for (int32 Count = 0; Count < Monsters.Num(); ++Count)
        {
            const int32 Index = Channel.MotionCursor % Monsters.Num();
            const auto& State = Monsters[Index];
            auto* Subscription = Channel.Subscriptions.Find(State.InstanceId);
            if (Subscription && Channel.IsDelivered(Subscription->BirthSequence) && !ForgottenSet.Contains(State.InstanceId))
            {
                // 死亡姿势已经送达的身体不再反复发送移动记录
                if (State.Behavior == EBBBMonsterBehavior::Dead && Subscription->bSentDeathPose)
                {
                    Channel.MotionCursor = (Index + 1) % Monsters.Num();
                    continue;
                }
                const double Distance = FVector::DistSquared(View, State.Location);
                if (OutsidePeerView(View, Forward, State.Location, RelevancyExitDistSq))
                {
                    Channel.MotionCursor = (Index + 1) % Monsters.Num();
                    continue;
                }
                const bool bHigh = Distance < FMath::Square(2500.0)
                    || (Distance < FMath::Square(6000.0) && State.Traversal.Kind != 0);
                const float Interval = bHigh ? 0.066f : Distance < FMath::Square(8000.0) ? 0.18f : 0.5f;
                const bool bChanged = State.Revision != Subscription->MotionRevision;
                if (Now < Subscription->NextMotionAt && (!bChanged || Now - Subscription->LastMotionAt < Interval))
                {
                    Channel.MotionCursor = (Index + 1) % Monsters.Num();
                    continue;
                }
                const auto& CachedMotion = MotionWireSlots[Index];
                const bool bAdded = (CachedMotion.Key == State.Revision && CachedMotion.Value.IsValid())
                    ? Batch.TryAddEncoded(CachedMotion.Value, MotionBudgetBytes)
                    : Batch.TryAdd(MakeActionRecord(State, ERecord::Motion), MotionBudgetBytes);
                if (!bAdded)
                {
                    break;
                }
                Subscription->LastMotionAt = Now;
                Subscription->MotionRevision = State.Revision;
                Subscription->NextMotionAt = Now + (bChanged ? FMath::Max(Interval, 0.20f) : bHigh ? 0.50f : 1.0f);
            }
            Channel.MotionCursor = (Index + 1) % Monsters.Num();
        }
        if (Batch.IsEmpty())
        {
            break;
        }
        Out.MotionBatches.Add(MoveTemp(Batch));
    }
}

bool ABBBMassNetworkActor::CanRetireMonster(const FGuid& Id) const
{
    const auto* Versions = DamageRevisions.Find(Id);
    // 各个玩家收到的进度可能不同 回收前逐个检查仍订阅这只小怪的连接
    for (const auto& Pair : PeerChannels)
    {
        if (const auto* Channel = Pair.Value.Get())
        {
            const auto* Subscription = Channel->Subscriptions.Find(Id);
            if (Subscription && (!Subscription->bSentDeathPose || !Channel->IsDelivered(Subscription->DeliverySequence)
                || (Versions && Versions->ContainsByPredicate([Subscription](uint64 Version)
                    { return Version > Subscription->DamageRevision; }))))
            {
                return false;
            }
        }
    }
    return true;
}

FMassEntityHandle ABBBMassNetworkActor::FindEntity(const FGuid& InstanceId) const
{
    const auto* Entity = LocalEntities.Find(InstanceId);
    return Entity != nullptr ? *Entity : FMassEntityHandle();
}

bool ABBBMassNetworkActor::ReportLocalDamage(const FGuid& InstanceId, const FBBBMonsterDamageTotals& Contribution)
{
    const auto* Submitted = SubmittedDamage.Find(InstanceId);
    if ((Contribution.Parts.Sum() <= 0.0 && Contribution.LastHitResult.Sequence == 0)
        || (Submitted && !Contribution.Parts.Exceeds(Submitted->Parts)
            && !Contribution.Destruction.Exceeds(Submitted->Destruction)
            && Contribution.LastHitResult.Sequence <= Submitted->LastHitResult.Sequence))
    {
        return true;
    }
    if (Contribution.IsValid())
    {
        // 同一只小怪在真正发送前可能又有变化 这里保留最新的一份累计结果
        PendingDamageReports.Add(InstanceId, Contribution);
    }
    return false;
}

void ABBBMassNetworkActor::TickStreamReceive(UWorld* World, ELevelTick, float)
{
    if (World != GetWorld())
    {
        return;
    }
    if (World->IsPlayingReplay())
    {
        ReceiveReplay();
        return;
    }
    if (HasAuthority())
    {
        return;
    }
    if (!LocalControl.IsValid())
    {
        for (TActorIterator<ABBBMonsterStreamChannel> It(World); It; ++It)
        {
            if (It->IsControl() && It->GetOwner() == World->GetFirstPlayerController())
            {
                LocalControl = *It;
                break;
            }
        }
    }
    if (auto* Channel = LocalControl.Get())
    {
        Channel->PumpReceive(*this);
    }
}

void ABBBMassNetworkActor::FlushPendingDamageReports()
{
    auto* Channel = LocalControl.Get();
    if (!Channel || !Channel->CanUpload())
    {
        return;
    }
    UWorld& World = *GetWorld();
    const float Now = World.GetTimeSeconds();
    if (PendingDamageReports.IsEmpty() || Now < NextUploadAt)
    {
        return;
    }
    const auto* Driver = World.GetNetDriver();
    const auto* Connection = Driver ? Driver->ServerConnection.Get() : nullptr;
    // 连接暂时发不出去时保留待发送记录 不提前当成已经交付
    if (Connection && !Connection->IsNetReady())
    {
        return;
    }

    FBBBMonsterStreamBatch Batch;
    for (auto It = PendingDamageReports.CreateIterator(); It; ++It)
    {
        const uint16 NetId = GuidToNetId.FindRef(It.Key());
        if (!Batch.TryAdd(MakeDamageRecord(It.Key(), NetId, It.Value(), false), FBBBMonsterStreamBatch::ReliableBytes))
        {
            break;
        }
        SubmittedDamage.Add(It.Key(), It.Value());
        It.RemoveCurrent();
    }
    if (!Batch.IsEmpty())
    {
        NextUploadAt = Now + 0.066f;
        Channel->SendUpload(Batch);
    }
}

void ABBBMassNetworkActor::ReceivePlayerDamage(const FGuid& InstanceId, const FBBBMonsterDamageTotals& Value)
{
    if (const auto Entity = FindEntity(InstanceId); Entity.IsSet() && Value.IsValid())
    {
        FBBBMonsterDamageTotalsRemoteMessagePacket Packet;
        Packet.InstanceId = InstanceId;
        Packet.Include(Value);
        GetWorld()->GetSubsystem<UBBBMassSubsystem>()->SubmitInput(Entity, MoveTemp(Packet));
    }
}

bool ABBBMassNetworkActor::ReceiveMonsterRecord(const FBBBMonsterStreamRecord& Record)
{
    const auto& Item = Record.Action;
    // 出生记录建立短编号和实例编号的对应关系 后续更新才找得到目标
    if (Record.Kind == ERecord::Birth && Item.NetId != 0 && Item.InstanceId.IsValid())
    {
        NetIdToGuid.Add(Item.NetId, Item.InstanceId);
        GuidToNetId.Add(Item.InstanceId, Item.NetId);
    }
    const FGuid Id = Item.InstanceId.IsValid() ? Item.InstanceId : FindInstanceId(Item.NetId);
    if (!Id.IsValid())
    {
        return Record.Kind != ERecord::Birth && Record.Kind != ERecord::Damage && Record.Kind != ERecord::InitialDamage;
    }
    if (Record.Kind == ERecord::Forget)
    {
        ForgetMonster(Id);
        return true;
    }

    auto* Mass = GetWorld()->GetSubsystem<UBBBMassSubsystem>();
    if (!Mass)
    {
        return false;
    }
    FMassEntityHandle Entity = FindEntity(Id);
    if (Record.Kind == ERecord::Damage || Record.Kind == ERecord::InitialDamage)
    {
        if (!Entity.IsSet())
        {
            return false;
        }
        FBBBMonsterDamageTotalsRemoteMessagePacket Packet;
        Packet.InstanceId = Id;
        Packet.Include(Record.Damage, Record.Kind == ERecord::InitialDamage);
        Mass->SubmitInput(Entity, MoveTemp(Packet));
        if (const auto* Index = ReplicationIndices.Find(Id))
        {
            auto& Values = Monsters[*Index].Contributions;
            if (auto* Value = Values.FindByPredicate([&Record](const auto& A) { return A.WriterKey() == Record.Damage.WriterKey(); }))
            {
                Value->Merge(Record.Damage);
            }
            else
            {
                Values.Add(Record.Damage);
            }
        }
        return true;
    }

    const auto* Last = ReceivedRevisions.Find(Id);
    // 已处理过的版本不重复应用 旧位置也不能把镜像拖回去
    if (Last && int32(Item.Revision - *Last) <= 0)
    {
        return true;
    }
    if (!Entity.IsSet())
    {
        if (Record.Kind != ERecord::Birth)
        {
            return true;
        }
        auto* Preparation = GetWorld()->GetSubsystem<UBBBMonsterSpawnPreparationSubsystem>();
        if (Preparation && !Preparation->IsInitialized() && Preparation->GetFailure().IsEmpty())
        {
            // 本地还没准备好时保留这一批 等下次从这里继续
            return false;
        }
        const UBBBMonsterDefinition* Definition = nullptr;
        Entity = Preparation ? Preparation->CreateMirrorMonster(Record.MonsterTypeIndex, Definition) : FMassEntityHandle();
        if (!Entity.IsSet() || !Definition)
        {
            UE_LOG(LogTemp, Error, TEXT("[BBBMassNetwork] 拒绝创建未初始化的客机镜像僵尸 TypeIndex=%u"), Record.MonsterTypeIndex);
            return false;
        }
        LocalEntities.Add(Id, Entity);
        ReplicationIndices.Add(Id, Monsters.Add(Item));
        Monsters.Last().Definition = const_cast<UBBBMonsterDefinition*>(Definition);
    }

    auto& Current = Monsters[ReplicationIndices.FindChecked(Id)];
    auto* Definition = Current.Definition.Get();
    const uint32 BirthSeed = Current.BirthSeed;
    const uint16 CachedNetId = Item.NetId != 0 ? Item.NetId : Current.NetId;
    auto Contributions = MoveTemp(Current.Contributions);
    Current = Item;
    Current.InstanceId = Id;
    Current.NetId = CachedNetId;
    Current.Definition = Definition;
    Current.BirthSeed = BirthSeed;
    Current.Contributions = MoveTemp(Contributions);
    ReceivedRevisions.Add(Id, Item.Revision);

    FBBBMonsterStateAuthorityFactPacket Packet;
    Packet.InstanceId = Id;
    Packet.BirthSeed = BirthSeed;
    FMemory::Memcpy(Packet.DismembermentPresets, Item.DismembermentPresets, sizeof(Item.DismembermentPresets));
    Packet.Revision = Item.Revision;
    Packet.Transform = FTransform(Item.Rotation, Item.Location);
    Packet.Velocity = Item.Velocity;
    Packet.Behavior = Item.Behavior;
    Packet.ActionId = Item.ActionId;
    const AGameStateBase* GameState = GetWorld()->GetGameState();
    const double LocalTime = GetWorld()->GetTimeSeconds();
    const double ServerTime = GameState ? GameState->GetServerWorldTimeSeconds() : LocalTime;
    Packet.StateEnteredTime = LocalTime - FMath::Max(0.0, ServerTime - Item.StateEnteredTime);
    Packet.bHasCrawlTime = Item.CrawlStartedAt >= 0.0f;
    Packet.CrawlStartedAt = Packet.bHasCrawlTime ? LocalTime - FMath::Max(0.0, ServerTime - Item.CrawlStartedAt) : -1.0f;
    Packet.Traversal = Item.Traversal;
    Packet.Special = Item.Special;
    Packet.Special.StartedAt = LocalTime - FMath::Max(0.0, ServerTime - Item.Special.StartedAt);
    if (Packet.Traversal.Kind != 0)
    {
        Packet.Traversal.StartedAt = LocalTime - FMath::Max(0.0, ServerTime - Item.Traversal.StartedAt);
    }
    Mass->SubmitInput(Entity, MoveTemp(Packet));
    return true;
}

void ABBBMassNetworkActor::ForgetMonster(const FGuid& Id)
{
    FMassEntityHandle Entity;
    if (LocalEntities.RemoveAndCopyValue(Id, Entity))
    {
        GetWorld()->GetSubsystem<UBBBMassSubsystem>()->DestroyEntity(Entity);
    }
    ReceivedRevisions.Remove(Id);
    SubmittedDamage.Remove(Id);
    PendingDamageReports.Remove(Id);
    uint16 RemovedNetId = 0;
    if (GuidToNetId.RemoveAndCopyValue(Id, RemovedNetId))
    {
        NetIdToGuid.Remove(RemovedNetId);
    }
    int32 Index = INDEX_NONE;
    if (ReplicationIndices.RemoveAndCopyValue(Id, Index))
    {
        // RemoveAtSwap 会把最后一个元素补到空位 还要更新被挪动对象的索引
        Monsters.RemoveAtSwap(Index, 1, EAllowShrinking::No);
        if (Monsters.IsValidIndex(Index))
        {
            ReplicationIndices.Add(Monsters[Index].InstanceId, Index);
        }
    }
}

void ABBBMassNetworkActor::PublishReplay()
{
    int32 Page = 0;
    FBBBMonsterStreamBatch Batch;
    const auto Flush = [&]()
    {
        if (Batch.IsEmpty())
        {
            return;
        }
        if (!ReplayPages.IsValidIndex(Page))
        {
            ReplayPages.Add(SpawnStream(*GetWorld(), nullptr, true));
        }
        if (auto* Channel = ReplayPages[Page].Get())
        {
            Batch.Sequence = ++ReplayRevision;
            Channel->PublishReplay(MoveTemp(Batch));
        }
        ++Page;
        Batch = {};
    };
    const auto Add = [&](const FBBBMonsterStreamRecord& Record)
    {
        if (!Batch.TryAdd(Record, FBBBMonsterStreamBatch::ReliableBytes))
        {
            Flush();
            const bool bAdded = Batch.TryAdd(Record, FBBBMonsterStreamBatch::ReliableBytes);
            ensureMsgf(bAdded, TEXT("回放小怪单条记录超出预算"));
        }
    };
    const auto* Preparation = GetWorld() ? GetWorld()->GetSubsystem<UBBBMonsterSpawnPreparationSubsystem>() : nullptr;
    for (const auto& State : Monsters)
    {
        const auto BirthRecord = MakeActionRecord(State, ERecord::Birth, Preparation);
        if (BirthRecord.MonsterTypeIndex == MAX_uint8)
        {
            continue;
        }
        Add(BirthRecord);
        for (const auto& Contribution : State.Contributions)
        {
            Add(MakeDamageRecord(State.InstanceId, State.NetId, Contribution, false));
        }
    }
    Flush();
    for (int32 Index = ReplayPages.Num() - 1; Index >= Page; --Index)
    {
        if (auto* Channel = ReplayPages[Index].Get())
        {
            Channel->Destroy();
        }
        ReplayPages.RemoveAt(Index, 1, EAllowShrinking::No);
    }
}

void ABBBMassNetworkActor::ReceiveReplay()
{
    TSet<FGuid> Present;
    TSet<FGuid> NewBirths;
    TArray<const FBBBMonsterStreamRecord*, TInlineAllocator<256>> Damage;
    TSet<TWeakObjectPtr<ABBBMonsterStreamChannel>> ExistingPages;
    for (TActorIterator<ABBBMonsterStreamChannel> It(GetWorld()); It; ++It)
    {
        auto* Channel = *It;
        const auto& Page = Channel->ReadReplay();
        if (Page.Records.IsEmpty())
        {
            continue;
        }
        ExistingPages.Add(Channel);
        const bool bChanged = AppliedReplayPages.FindRef(Channel) != Page.Sequence;
        AppliedReplayPages.Add(Channel, Page.Sequence);
        for (const auto& Record : Page.Records)
        {
            if (Record.Kind == ERecord::Birth)
            {
                Present.Add(Record.Action.InstanceId);
                if (!FindEntity(Record.Action.InstanceId).IsSet())
                {
                    NewBirths.Add(Record.Action.InstanceId);
                }
                ReceiveMonsterRecord(Record);
            }
            if (bChanged && Record.Kind == ERecord::Damage)
            {
                Damage.Add(&Record);
            }
        }
    }
    for (auto It = AppliedReplayPages.CreateIterator(); It; ++It)
    {
        if (!ExistingPages.Contains(It.Key()))
        {
            It.RemoveCurrent();
        }
    }
    for (const auto* Record : Damage)
    {
        const FGuid ResolvedId = Record->Action.InstanceId.IsValid()
            ? Record->Action.InstanceId : FindInstanceId(Record->Action.NetId);
        if (NewBirths.Contains(ResolvedId))
        {
            FBBBMonsterStreamRecord Initial = *Record;
            Initial.Kind = ERecord::InitialDamage;
            ReceiveMonsterRecord(Initial);
        }
        else
        {
            ReceiveMonsterRecord(*Record);
        }
    }

    const double Now = GetWorld()->GetTimeSeconds();
    TArray<FGuid, TInlineAllocator<32>> Gone;
    for (const auto& Pair : LocalEntities)
    {
        if (Present.Contains(Pair.Key))
        {
            ReplayMissingSince.Remove(Pair.Key);
        }
        else if (Now - ReplayMissingSince.FindOrAdd(Pair.Key, Now) > 1.0)
        {
            Gone.Add(Pair.Key);
        }
    }
    for (const auto& Id : Gone)
    {
        ReplayMissingSince.Remove(Id);
        ForgetMonster(Id);
    }
}
