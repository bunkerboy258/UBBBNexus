#pragma once

#include "Components/ActorComponent.h"
#include "BBBMonsterGorePresentationComponent.generated.h"

class UBBBMonsterGoreDefinition;
class USkeletalMeshComponent;
class UMaterialInterface;
struct FBBBMonsterGoreFragment;
struct FBBBMonsterHitReactionFragment;

/** 唯一伤口呈现入口 只消费已成立的命中与损毁 不裁决生命 */
UCLASS(meta=(DisplayName="僵尸伤口表现"))
class ABBB_EVAC_API UBBBMonsterGorePresentationComponent final : public UActorComponent
{
    GENERATED_BODY()

public:
    /** @return 不注册逐实例逻辑更新 */
    UBBBMonsterGorePresentationComponent();

    UPROPERTY(Transient)
    TWeakObjectPtr<AActor> ResidueSource;

    /**
     * @param Definition 共享伤口配置
     * @param Facts 当前八区毁伤和五处断肢
     * @param Hit 当前命中
     * @param Velocity 已成立速度
     * @param Seed 稳定出生种子
     * @param bRestore 是否只还原当前外观
     * @param bForceCloseDetail 近距离是否强制补齐可见组织
     * @return 无
     */
    void Apply(const UBBBMonsterGoreDefinition& Definition, const FBBBMonsterGoreFragment& Facts,
        const FBBBMonsterHitReactionFragment& Hit, const FVector& Velocity, uint32 Seed, bool bRestore, bool bForceCloseDetail = false);

    /** @param Definition 当前身体资源 @param Facts 当前毁伤 @param bOnlyRequired 只准备已有伤口需要的组织 @return 本次是否执行了一个准备步骤 */
    bool PrepareNext(const UBBBMonsterGoreDefinition &Definition, const FBBBMonsterGoreFragment &Facts, bool bOnlyRequired);

    /** @return 清除载体参数 不改变实体伤口 */
    void ResetPresentation();

    /** @return 当前绑定的主身体 不包含组织跟随组件 */
    const USkeletalMeshComponent* GetBody() const { return Body.Get(); }

    /** @param EndPlayReason 关闭原因 @return 回收表现载体 */
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<USkeletalMeshComponent> Body;

    UPROPERTY(Transient)
    TObjectPtr<USkeletalMeshComponent> Tissue[6];

    UPROPERTY(Transient)
    TObjectPtr<const UBBBMonsterGoreDefinition> AppliedDefinition;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInterface>> OriginalMaterials;

    /** 仅去重短时掉落 不作为损毁事实 */
    uint8 AppliedPresets[5] = {};
    /** 上次提交到身体材质的八区毁伤强度 */
    uint8 AppliedDestructionStrengths[8] = {};
    /** 上次组织显示所使用的身体细节档位 */
    int32 AppliedBodyLOD = INDEX_NONE;
    /** 上次组织显示是否使用近距离细节 */
    bool bAppliedCloseDetail = false;
    /** 绑定重置或新建组织后需要完整提交 */
    bool bNeedsGoreRefresh = true;
    bool bUsingDamageMaterials = false;
    /** 当前身体的毁伤材质已经提交原生 PSO 准备 */
    bool bDamagePSORequested = false;

    /** @param Definition 共享配置 @return 是否准备完成 */
    bool Prepare(const UBBBMonsterGoreDefinition& Definition);
};
