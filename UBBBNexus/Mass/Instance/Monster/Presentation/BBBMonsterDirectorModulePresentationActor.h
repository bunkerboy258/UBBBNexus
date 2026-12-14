#pragma once
#include "GameFramework/Actor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDirectorModuleKind.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpawnPoolEntry.h"
#include "BBBMonsterDirectorModulePresentationActor.generated.h"

class ABBBMonsterDirectorPresentationActor;
class UBoxComponent;
class UBBBMonsterDirectorBillboardComponent;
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

    /** 未绑定尸潮触发器的区域内一次性铺怪数量 零表示周期性刷怪区 */
    UPROPERTY(EditInstanceOnly, Category = "导演", meta = (DisplayName = "固有僵尸数量", ClampMin = "0", ClampMax = "512", EditCondition = "Kind == EBBBMonsterDirectorModuleKind::Region", EditConditionHides))
    int32 PopulationCount = 0;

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

    /** 触发器可选事件标识（为空则使用 Actor 名称，供关卡逻辑按名触发） */
    UPROPERTY(EditInstanceOnly, Category = "导演", meta = (DisplayName = "事件标识", EditCondition = "Kind == EBBBMonsterDirectorModuleKind::Trigger", EditConditionHides))
    FName EventId;

    /** 触发器生成的尸潮是否出生即自动索敌追击玩家 */
    UPROPERTY(EditInstanceOnly, Category = "导演", meta = (DisplayName = "尸潮自动索敌", EditCondition = "Kind == EBBBMonsterDirectorModuleKind::Trigger", EditConditionHides))
    bool bHordeAutoTarget = true;

    /** 出生后是否立即警觉主动追击玩家 */
    UPROPERTY(EditInstanceOnly, Category = "导演", meta = (DisplayName = "出生即警觉", EditCondition = "Kind != EBBBMonsterDirectorModuleKind::Trigger", EditConditionHides))
    bool bAlertOnSpawn = false;

    /** 区域或触发器共同使用的可编辑范围 */
    UPROPERTY(VisibleAnywhere, Category = "导演", meta = (DisplayName = "模块范围"))
    TObjectPtr<UBoxComponent> Bounds;

    /** @return 用于当前关卡绑定的自动标识 */
    FName GetModuleId() const { return GetFName(); }

    /** @return 触发器对应的事件标识 */
    FName GetEventId() const { return !EventId.IsNone() ? EventId : GetFName(); }

    /**
     * @param OwnerDirector	接收进入触发盒请求的导演
     * @return 无返回值
     */
    void Arm(ABBBMonsterDirectorPresentationActor& OwnerDirector);

private:
#if WITH_EDITORONLY_DATA
    /** 世界位置与当前模块一致的编辑器拾取图标 */
    UPROPERTY()
    TObjectPtr<UBBBMonsterDirectorBillboardComponent> EditorIcon;
#endif

    UFUNCTION()
    void OnEntered(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComponent,
        int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);

    /** 触发盒进入事件的当前收件方 */
    TWeakObjectPtr<ABBBMonsterDirectorPresentationActor> Director;
};
