#pragma once
#include "GameFramework/Actor.h"
#include "MassEntityTypes.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDirectorEventWaveDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpawnRegionDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterDirectorStatus.h"
#include "BBBMonsterDirectorPresentationActor.generated.h"

class UBBBMonsterDirectorDefinition;
class APlayerState;
class UMassEntityConfigAsset;
class ABBBMonsterDirectorModulePresentationActor;
class UBBBMonsterDefinition;
class UBBBMonsterSpawnDefinition;

/** 运行时地图导演：预加载阶段向僵尸系统派发池化初始化指令，运行时由 Mass 在服务端执行调度 */
UCLASS(Blueprintable, meta = (DisplayName = "副本小怪导演"))
class ABBB_EVAC_API ABBBMonsterDirectorPresentationActor : public AActor
{
    GENERATED_BODY()
public:
    ABBBMonsterDirectorPresentationActor();

    /** 关卡导演静态规则 包含上限与动态波次节拍 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Director", meta = (DisplayName = "导演定义"))
    TObjectPtr<UBBBMonsterDirectorDefinition> Definition;

    /** 仅装配导演 Trait 的 Mass 模板 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Director", meta = (DisplayName = "导演实体模板"))
    TObjectPtr<UMassEntityConfigAsset> EntityConfig;

    /** 编辑器导演放置并登记在该地图中的三类预制模块（单个僵尸 / 刷怪区域 / 尸潮触发器） */
    UPROPERTY(VisibleInstanceOnly, Category = "Director", meta = (DisplayName = "关卡导演模块"))
    TArray<TObjectPtr<ABBBMonsterDirectorModulePresentationActor>> Modules;

    /** 编辑器导演在保存地图时烘焙的唯一僵尸池初始化指令清单 */
    UPROPERTY(VisibleInstanceOnly, Category = "Director", meta = (DisplayName = "烘焙僵尸类型"))
    TArray<TObjectPtr<UBBBMonsterDefinition>> BakedMonsterTypes;

    /** 编辑器导演根据触发器模块烘焙的事件波次摘要（供关卡任务系统只读查询） */
    UPROPERTY(VisibleInstanceOnly, Category = "Director", meta = (DisplayName = "烘焙事件波次"))
    TArray<FBBBMonsterDirectorEventWaveDefinition> BakedEventWaves;

    /** 在 BeginPlay 自动启动导演 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Director", meta = (DisplayName = "运行时自动开始"))
    bool bAutoStart = true;

    /**
     * @param Error	无效配置的原因
     * @return 当前地图导演配置与模块绑定是否完整
     */
    bool ValidateConfiguration(FString& Error) const;

    /** @return 本关是否存在指定的触发器事件波次 */
    bool HasEventWave(FName EventId) const;

    /** @return 当前导演的只读运行状态 */
    UFUNCTION(BlueprintPure, Category = "Director", meta = (DisplayName = "读取导演状态"))
    FBBBMonsterDirectorStatus ReadStatus() const;

    /** @return 是否成功提交开始输入 */
    UFUNCTION(BlueprintCallable, Category = "Director", meta = (DisplayName = "开始导演"))
    bool StartDirector();

    /** @return 是否成功提交停止输入 */
    UFUNCTION(BlueprintCallable, Category = "Director", meta = (DisplayName = "停止导演"))
    bool StopDirector();

    /**
     * @param bPaused	是否暂停周期性动态波次
     * @return 是否成功提交设置输入
     */
    UFUNCTION(BlueprintCallable, Category = "Director", meta = (DisplayName = "暂停或恢复动态波次"))
    bool SetDynamicHordePaused(bool bPaused);

    /**
     * @param EventId	触发器事件标识
     * @param InitialTarget	可选的指定初始目标玩家 为空则自动锁定最近玩家
     * @return 是否成功提交触发输入
     */
    UFUNCTION(BlueprintCallable, Category = "Director", meta = (DisplayName = "触发预制波次"))
    bool TriggerEventWave(FName EventId, APlayerState* InitialTarget = nullptr);

    /**
     * @param EventId	要停止的预制波次标识 None 表示停止全部
     * @return 是否成功提交停止输入
     */
    UFUNCTION(BlueprintCallable, Category = "Director", meta = (DisplayName = "停止预制波次"))
    bool StopEventWave(FName EventId = NAME_None);

    /**
     * @param Packet	投给当前导演实体的输入
     * @return 是否成功投递
     */
    template<typename TPacket>
    bool SubmitInput(TPacket&& Packet)
    {
        return EnsureEntity() && GetWorld()->GetSubsystem<UBBBMassSubsystem>()->SubmitInput(Entity, Forward<TPacket>(Packet));
    }

    virtual void PostInitializeComponents() override;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    /** 只保存所属实体句柄 不持有导演玩法状态 */
    FMassEntityHandle Entity;
    /** 源自关卡预制模块的只读调度规则 */
    UPROPERTY(Transient)
    TObjectPtr<UBBBMonsterDirectorDefinition> RuntimeDefinition;
    /** 模块独享的出生规则及其名单 */
    UPROPERTY(Transient)
    TArray<TObjectPtr<UBBBMonsterSpawnDefinition>> RuntimeSpawnDefinitions;

    bool BuildModuleLayout(TArray<FBBBMonsterSpawnRegionDefinition>& OutRegions, FString& Error);
    void StartPreparedLayout();
    /** @return 在服务端游戏世界安全创建当前入口所属实体 */
    bool EnsureEntity();
};
