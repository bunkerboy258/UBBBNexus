#pragma once
#include "GameFramework/Actor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDirectorModuleKind.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpawnPoolEntry.h"
#include "BBBMonsterDirectorModulePresentationActor.generated.h"

class ABBBMonsterDirectorPresentationActor;
class UBoxComponent;
class UBBBMonsterDefinition;
class UPrimitiveComponent;

/** 地图上的单只僵尸 刷怪范围或尸潮触发范围 */
UCLASS(NotPlaceable, meta = (DisplayName = "导演模块"))
class ABBB_EVAC_API ABBBMonsterDirectorModulePresentationActor final : public AActor
{
    GENERATED_BODY()
public:
    ABBBMonsterDirectorModulePresentationActor();

    /** 模块类型由导演工具在创建时指定 */
    UPROPERTY(VisibleInstanceOnly, Category = "导演", meta = (DisplayName = "模块类型"))
    EBBBMonsterDirectorModuleKind Kind = EBBBMonsterDirectorModuleKind::Region;

    /** 单只僵尸的定义 */
    UPROPERTY(EditInstanceOnly, Category = "导演", meta = (DisplayName = "僵尸种类", EditCondition = "Kind == EBBBMonsterDirectorModuleKind::PlacedMonster", EditConditionHides))
    TObjectPtr<UBBBMonsterDefinition> Monster;

    /** 区域内候选种类及相对权重 */
    UPROPERTY(EditInstanceOnly, Category = "导演", meta = (DisplayName = "僵尸名单", EditCondition = "Kind == EBBBMonsterDirectorModuleKind::Region", EditConditionHides))
    TArray<FBBBMonsterSpawnPoolEntry> Entries;

    /** 触发时同一轮使用的全部区域 */
    UPROPERTY(VisibleInstanceOnly, Category = "导演", meta = (DisplayName = "绑定区域", EditCondition = "Kind == EBBBMonsterDirectorModuleKind::Trigger", EditConditionHides))
    TArray<TObjectPtr<ABBBMonsterDirectorModulePresentationActor>> Areas;

    /** 整场尸潮每轮对每个区域申请的数量 */
    UPROPERTY(EditInstanceOnly, Category = "导演", meta = (DisplayName = "每区每轮数量", ClampMin = "1", ClampMax = "512", EditCondition = "Kind == EBBBMonsterDirectorModuleKind::Trigger", EditConditionHides))
    int32 CountPerRound = 4;

    /** 零表示持续到任务明确停止 */
    UPROPERTY(EditInstanceOnly, Category = "导演", meta = (DisplayName = "总轮数", ClampMin = "0", ClampMax = "1000", EditCondition = "Kind == EBBBMonsterDirectorModuleKind::Trigger", EditConditionHides))
    int32 RoundCount = 2;

    /** 前一轮全部区域结算后到下一轮的间隔 */
    UPROPERTY(EditInstanceOnly, Category = "导演", meta = (DisplayName = "轮次间隔", ClampMin = "0.5", Units = "s", EditCondition = "Kind == EBBBMonsterDirectorModuleKind::Trigger", EditConditionHides))
    float RoundInterval = 4.0f;

    /** 区域或触发器共同使用的可编辑范围 */
    UPROPERTY(VisibleAnywhere, Category = "导演", meta = (DisplayName = "模块范围"))
    TObjectPtr<UBoxComponent> Bounds;

    /** @return 用于当前关卡绑定的自动标识 */
    FName GetModuleId() const { return GetFName(); }

    /**
     * @param OwnerDirector	接收进入触发盒请求的导演
     * @return 无返回值
     */
    void Arm(ABBBMonsterDirectorPresentationActor& OwnerDirector);

private:
    UFUNCTION()
    void OnEntered(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComponent,
        int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);

    /** 触发盒进入事件的当前收件方 */
    TWeakObjectPtr<ABBBMonsterDirectorPresentationActor> Director;
};
