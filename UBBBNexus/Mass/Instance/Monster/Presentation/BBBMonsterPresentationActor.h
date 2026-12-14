#pragma once

#include "GameFramework/Actor.h"
#include "BBBMonsterPresentationActor.generated.h"

class USkeletalMeshComponent;
class UBBBMonsterPresentationComponent;
class UBBBMonsterHitReactionComponent;
class UPhysicalAnimationComponent;
class UBBBMonsterSoundPresentationComponent;
class UAudioComponent;
class UBBBMonsterGorePresentationComponent;
class UBBBMonsterPresentationDefinition;
class UMaterialInterface;

/** 仅承载小怪模型和动画的临时表现对象 */
UCLASS(BlueprintType)
class ABBB_EVAC_API ABBBMonsterPresentationActor : public AActor
{
    GENERATED_BODY()

public:
    /** @param Settings 共享表现配置 @return 是否成功绑定 */
    bool ConfigurePresentation(const UBBBMonsterPresentationDefinition* Settings);
    /** @return 只还原 Mass 部位损毁的表现组件 */
    UBBBMonsterGorePresentationComponent* GetMonsterGore() const;

    /** @return 局部物理回弹组件 */
    UBBBMonsterHitReactionComponent* GetMonsterHitReaction() const { return HitReaction; }

    /** 创建不参与玩法碰撞的表现对象 */
    ABBBMonsterPresentationActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

    /** @return 小怪骨骼网格 */
    UFUNCTION(BlueprintPure, Category = "BBB|小怪")
    USkeletalMeshComponent* GetMonsterMesh() const;

    /** @return 小怪动画桥接组件 */
    UFUNCTION(BlueprintPure, Category = "BBB|小怪")
    UBBBMonsterPresentationComponent* GetMonsterPresentation() const;

    /** @return 小怪声音桥接组件 */
    UBBBMonsterSoundPresentationComponent* GetMonsterSoundPresentation() const;

    /** @return 不打断声线的地面接触声道 */
    UAudioComponent* GetMonsterContactAudio() const;

    /**
     * 隐藏或回收表现演员时停止声音
     * @param bNewHidden	当前隐藏结果
     * @return 无返回值
     */
    virtual void SetActorHiddenInGame(bool bNewHidden) override;

    /**
     * 按集体强化档位驱动整体生化绿光覆盖材质的平滑淡入淡出（带状态脏检查，未激活时零开销）
     * @param GlowTier	0=关闭，1=周围被强化僵尸，2=Tank 自身
     * @param DeltaTime	当前帧步长（秒）
     * @param bImmediate	是否立即跳转（隐藏/对象池复用重置时跳过淡出）
     * @return 无返回值
     */
    void ApplyBuffGlowVisual(uint8 GlowTier, float DeltaTime = 0.0f, bool bImmediate = false);

private:
    /** 仅在配置或身体关联变化时重新装配资源 */
    UPROPERTY(Transient)
    TObjectPtr<const UBBBMonsterPresentationDefinition> PresentationSettings;
    /** 本地断肢与封口表现 */
    UPROPERTY(VisibleAnywhere, Category = "小怪|断肢", meta = (DisplayName = "断肢表现组件"))
    TObjectPtr<UBBBMonsterGorePresentationComponent> Gore;

    /** 无独立更新的接触声音组件 */
    UPROPERTY(VisibleAnywhere, Category = "小怪|声音", meta = (DisplayName = "地面接触声道"))
    TObjectPtr<UAudioComponent> ContactAudio;

    /** 单体固定声线与声音播放桥接 */
    UPROPERTY(VisibleAnywhere, Category = "小怪|声音", meta = (DisplayName = "声音表现组件"))
    TObjectPtr<UBBBMonsterSoundPresentationComponent> SoundPresentation;

    /** 局部物理回弹表现 */
    UPROPERTY(VisibleAnywhere, Category = "小怪|受击", meta = (DisplayName = "局部受击组件"))
    TObjectPtr<UBBBMonsterHitReactionComponent> HitReaction;

    /** 骨骼恢复驱动 */
    UPROPERTY(VisibleAnywhere, Category = "小怪|受击", meta = (DisplayName = "骨骼恢复组件"))
    TObjectPtr<UPhysicalAnimationComponent> PhysicalAnimation;

    /** 骨骼网格 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BBB|小怪", meta = (AllowPrivateAccess = "true", DisplayName = "小怪骨骼网格"))
    TObjectPtr<USkeletalMeshComponent> MonsterMesh;

    /** 动画桥接 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BBB|小怪", meta = (AllowPrivateAccess = "true", DisplayName = "小怪表现组件"))
    TObjectPtr<UBBBMonsterPresentationComponent> MonsterPresentation;

    /** 当前已挂载的绿光覆盖材质档位（0=关 1=周围僵尸 2=Tank 自身），用于脏检查避免每帧重复触碰渲染状态 */
    uint8 ActiveBuffGlowTier = 0;

    /** 当前淡入淡出进度（0~1） */
    float BuffGlowAlpha = 0.0f;

    /** 上次写入 CustomPrimitiveData[10] 的平滑权重，避免稳态重复提交渲染参数 */
    float AppliedBuffGlowAlpha = -1.0f;
};
