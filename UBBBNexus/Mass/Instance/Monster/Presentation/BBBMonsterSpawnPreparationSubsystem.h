#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "Mass/EntityHandle.h"
#include "StructUtils/StructView.h"
#include "BBBMonsterSpawnPreparationSubsystem.generated.h"

class UBBBMonsterDefinition;
class UMassProcessor;

/** 僵尸系统唯一的池化初始化入口与实体创建网关（仅对运行时导演与内部生成/镜像链路开放） */
UCLASS()
class ABBB_EVAC_API UBBBMonsterSpawnPreparationSubsystem final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    /** 地图预加载与资源池准备就绪时触发 */
    FSimpleMulticastDelegate OnReady;

    /** @return 本关僵尸池是否已完成初始化且无错误 */
    bool IsInitialized() const { return bInitialized && Failure.IsEmpty(); }

    /** @return 本关是否仍处于等待预加载完成或初始化失败状态 */
    bool IsBlocking() const { return !bInitialized || !Failure.IsEmpty(); }

    /**
     * 严格白名单校验：未经过地图预加载初始化的僵尸类型一律拒绝
     * @param Definition	本次生成使用的小怪定义
     * @return 该定义是否属于本关已初始化的类型清单
     */
    bool Allows(const UBBBMonsterDefinition& Definition) const;

    /** @return 已注册类型的稳定 1 字节索引（未注册或未初始化返回 INDEX_NONE） */
    int32 FindTypeIndex(const UBBBMonsterDefinition& Definition) const;

    /** @return 按网络 1 字节类型索引解析已初始化的小怪定义（未初始化或越界返回空） */
    UBBBMonsterDefinition* ResolveType(uint8 TypeIndex) const;

    /** @return 使当前关卡拒绝刷怪的失败原因 */
    const FString& GetFailure() const { return Failure; }

    virtual void Tick(float DeltaSeconds) override;
    virtual bool IsTickable() const override;
    virtual TStatId GetStatId() const override;

private:
    friend class ABBBMonsterDirectorPresentationActor;
    friend class UBBBMonsterSpawnProcessor;
    friend class ABBBMassNetworkActor;
#if WITH_DEV_AUTOMATION_TESTS
    friend class UBBBMassValidationLibrary;
#endif

    /**
     * 仅运行时导演在地图预加载阶段（PostInitializeComponents）调用：登记本关类型白名单并同步预热池
     * @param Definitions	编辑器导演烘焙的唯一小怪类型清单
     * @return 是否成功进入初始化/已就绪
     */
    bool InitializePool(const TArray<TObjectPtr<UBBBMonsterDefinition>>& Definitions);

    /**
     * 仅权威生成处理器调用：校验白名单后经唯一内部通道批量创建僵尸实体
     */
    bool CreateMonsters(const UBBBMonsterDefinition& Definition, int32 Count, FConstStructView SpawnData,
        TSubclassOf<UMassProcessor> Initializer, TArray<FMassEntityHandle>& OutCreated);

    /**
     * 仅网络镜像载体调用：按 1 字节已初始化类型索引创建客机镜像僵尸（未初始化直接拒绝）
     */
    FMassEntityHandle CreateMirrorMonster(uint8 TypeIndex, const UBBBMonsterDefinition*& OutDefinition);

    /** 关卡运行期间唯一允许的静态类型清单（顺序即主客机共享的 uint8 类型索引） */
    UPROPERTY()
    TArray<TObjectPtr<UBBBMonsterDefinition>> Types;

    /** 尚未完成渲染预热的下一个类型下标 */
    int32 NextType = 0;

    /** 开始准备时的真实时间 */
    double RequestedAt = 0.0;

    /** 是否已收到导演预加载初始化指令 */
    bool bRequested = false;

    /** 本关僵尸类型白名单与资源池是否已就绪 */
    bool bInitialized = false;

    /** 初始化失败原因 */
    FString Failure;

    bool TryPrepareRemaining(UWorld& World, float DeltaSeconds);
    void Reject(const FString& Reason);
};
