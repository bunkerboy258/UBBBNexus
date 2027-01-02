#pragma once
#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/BBBCharacterPhysicalPresentationSystem.h"
#include "BBBWork/UBBBNexus/Character/Config/BBBCharacterConfig.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Definitions/BBBCharacterInputSlotSelector.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/BBBCharacterAimSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/BBBCharacterAnimationSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/BBBCharacterInteractionSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LocomotionSystem/BBBCharacterLocomotionSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/NetworkSystem/BBBCharacterNetworkSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/BBBCharacterParseSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/Core/Update/BBBCharacterUpdatePipeline.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "GameFramework/Character.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ItemSystem/BBBCharacterItemSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/TraversalSystem/BBBCharacterTraversalSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/BBBCharacterLifeSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/StaminaSystem/BBBCharacterStaminaSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/BBBCharacterCameraSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/BBBCharacterAppearanceSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PickupSystem/BBBCharacterPickupSystem.h"
#include "BBBCharacter.generated.h"
class FBBBCharacterInitializer;
class FBBBCharacterShutdown;
class UBBBAnimInstance;
class UBBBCharacterNetworkComponent;
class UBBBEquipmentNetworkComponent;
class UBBBConsumable;
class UBBBItemDefinition;
class ABBBPlayerCameraSystem;
class ABBBEquipment;
class UBBBCharacterHitReactionComponent;
class UPhysicalAnimationComponent;

enum class EBBBCharacterMontageSlot : uint8
{
    /** 未知槽位 */
    Unknown,
    /** 全身槽位 */
    FullBody,
    /** 上半身槽位 */
    UpperBody,
    /** 瞄准前全身叠加槽位 */
    FullBodyAdditivePreAim,
    /** 上半身叠加槽位 */
    UpperBodyAdditive,
    /** 受击叠加槽位 */
    AdditiveHitReact
};

/**
 * 角色实例持有一份 RuntimeData 和一组业务系统.
 * SubmitInput 将请求写入黑板的固定槽位. CharacterUpdatePipeline 决定各系统何时读写黑板.
 */
UCLASS()
class ABBB_EVAC_API ABBBCharacter : public ACharacter
{
    GENERATED_BODY()

    /** 角色准备好时由初始化器把各系统和这名角色的运行数据连起来 */
    friend class FBBBCharacterInitializer;
    friend class FBBBCharacterShutdown;
    /** 每帧由主管线按顺序调用角色自己的系统 */
    friend class FBBBCharacterUpdatePipeline;

    friend class ABBBPlayerCameraSystem;

public:
    //// 角色状态查询
    /** @return 角色当前移动的世界空间速度 单位为厘米每秒 */
    FVector GetMovementVelocity() const;

    /** @return 当前角色已经成立的生命阶段 */
    UFUNCTION(BlueprintPure, Category = "BBB|生命", meta = (DisplayName = "当前生命阶段"))
    EBBBCharacterLifePhase GetLifePhase() const
    {
        return RuntimeData.Life.ReadLifeState().Phase;
    }

    /** @return 当前生命阶段的剩余生命 */
    UFUNCTION(BlueprintPure, Category = "BBB|生命", meta = (DisplayName = "当前生命"))
    float GetHealth() const
    {
        return RuntimeData.Life.ReadLifeState().Health;
    }

    /** @return 当前剩余护甲 */
    UFUNCTION(BlueprintPure, Category = "BBB|生命", meta = (DisplayName = "当前护甲"))
    float GetArmor() const
    {
        return RuntimeData.Life.ReadLifeState().Armor;
    }

    /** @return 当前剩余体力 */
    UFUNCTION(BlueprintPure, Category = "BBB|体力", meta = (DisplayName = "当前体力"))
    float GetStamina() const
    {
        return RuntimeData.Stamina.ReadStaminaState().Current;
    }

    /** @return 当前体力上限 */
    UFUNCTION(BlueprintPure, Category = "BBB|体力", meta = (DisplayName = "最大体力"))
    float GetMaximumStamina() const
    {
        return RuntimeData.Stamina.ReadStaminaState().Maximum;
    }

    /** @return 当前是否允许发起消耗体力的操作 */
    UFUNCTION(BlueprintPure, Category = "BBB|体力", meta = (DisplayName = "可消耗体力"))
    bool CanSpendStamina() const
    {
        const auto &Stamina = RuntimeData.Stamina.ReadStaminaState();
        return Stamina.bInitialized && !Stamina.bLockedUntilFull && Stamina.Current > 0.0f;
    }

    /** @return 本轮倒地标识 */
    uint64 GetDownedRevision() const
    {
        return RuntimeData.Life.ReadLifeState().DownedRevision;
    }
    /** @return 当前是否正在帮扶 */
    UFUNCTION(BlueprintPure, Category = "BBB|救援", meta = (DisplayName = "正在帮扶"))
    bool IsRescueHelping() const
    {
        return RuntimeData.Life.ReadRescueState().bHelping;
    }
    /** @return 当前是否正在被救援 */
    UFUNCTION(BlueprintPure, Category = "BBB|救援", meta = (DisplayName = "正在被救援"))
    bool IsRescueReceiving() const
    {
        return RuntimeData.Life.ReadRescueState().bReceiving;
    }
    /** @return 当前救援关系中的另一角色 */
    UFUNCTION(BlueprintPure, Category = "BBB|救援", meta = (DisplayName = "救援伙伴"))
    APawn *GetRescuePartner() const
    {
        return RuntimeData.Life.ReadRescueState().Partner.Get();
    }
    /** @return 当前救援操作标识 */
    uint64 GetRescueOperationId() const
    {
        return RuntimeData.Life.ReadRescueState().OperationId;
    }
    /** @return 最近的合格救援目标 */
    UFUNCTION(BlueprintPure, Category = "BBB|救援", meta = (DisplayName = "救援目标"))
    APawn *GetRescueTarget() const
    {
        return RuntimeData.Life.ReadRescueCandidateState().Target.Get();
    }
    /** @return 当前空间是否允许恢复 */
    bool CanRecoverFromDowned() const
    {
        return RuntimeData.Life.ReadRescueCandidateState().bCanRecover;
    }
    /** @return 当前救援的表现进度 */
    UFUNCTION(BlueprintPure, Category = "BBB|救援", meta = (DisplayName = "救援进度"))
    float GetRescueProgress() const
    {
        return RuntimeData.Life.ReadRescueState().Progress;
    }
    /** @return 最近救援结束原因 */
    UFUNCTION(BlueprintPure, Category = "BBB|救援", meta = (DisplayName = "救援结束原因"))
    FName GetRescueEndReason() const
    {
        return RuntimeData.Life.ReadRescueState().EndReason;
    }

    /** @return 角色当前是否允许操作主手物品 */
    UFUNCTION(BlueprintPure, Category = "BBB|装备", meta = (DisplayName = "装备可使用"))
    bool IsItemUsable() const
    {
        return RuntimeData.Life.ReadLifeState().bActionsAllowed;
    }

    //// 生命周期与引擎回调

    /** 构造角色并创建默认组件 */
    ABBBCharacter();

    /**
     * 游戏开始时通过初始化器装配全部运行时对象
     */
    virtual void BeginPlay() override;

    /**
     * 游戏结束时停止角色移动后更新
     * @param EndPlayReason 角色停止游戏的原因
     */
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    /**
     * 每帧驱动角色主更新管线
     * @param DeltaSeconds	帧间隔秒数
     */
    virtual void Tick(float DeltaSeconds) override;

    /**
     * 引擎命中适配器 只转发伤害输入
     * @param DamageAmount		本次生命损失
     * @param DamageEvent		引擎命中数据
     * @param EventInstigator	来源控制者 允许环境来源为空
     * @param DamageCauser		直接命中来源
     * @return 接受的伤害值 输入被拒绝时返回零
     */
    virtual float TakeDamage(float DamageAmount, const FDamageEvent &DamageEvent,
        AController *EventInstigator, AActor *DamageCauser) override;

    /**
     * 注册角色主管线与移动后更新函数
     * @param bRegister 是否注册更新函数
     */
    virtual void RegisterActorTickFunctions(bool bRegister) override;

    /** @return 始终返回true以向模拟代理复制真实移动加速度 */
    virtual bool ShouldReplicateAcceleration() const override;

    /**
     * 获取角色静态配置
     * @return 角色配置常量引用
     */
    const UBBBCharacterConfig &GetCharacterConfig() const
    {
        checkf(
            IsValid(CharacterConfigAsset),
            TEXT("角色 %s 缺少 UBBBCharacterConfig 资产"),
            *GetPathName());

        return *CharacterConfigAsset;
    }

    //// 外部输入

    /**
     * 编译期按包类型选择 RuntimeData.Parse.InputState 中的槽位.
     * 同一轮的请求由包自身合并. ParseSystem 消费槽位时再判断能否应用.
     * @param Packet	输入包
     * @return 无 提交时不执行动作
     */
    template<typename TPacket>
    void SubmitInput(TPacket &&Packet)
    {
        using FPacket = typename TDecay<TPacket>::Type;
        auto &Slot = RuntimeData.Parse.InputState.*TBBBCharacterInputSlotSelector<FPacket>::Member;

        Slot.Data.Accumulate(Packet);
        Slot.bActive = true;
    }

    //// 主手物品与装备查询

    /** @return 角色与装备共用的本帧动作时钟 */
    double GetActionTime() const
    {
        return RuntimeData.External.ReadWorldState().ActionTime;
    }

    /** @return 角色当前收取装备的事实 */
    const FBBBHandAction &GetHandAction() const
    {
        return RuntimeData.Interaction.ReadInteractionSelectionState().HandAction;
    }

    /** @return 玩法当前是否请求抵肩 */
    bool IsShoulderingWeapon() const
    {
        return RuntimeData.Locomotion.ReadLocomotionState().bShouldered;
    }

    /** @return 当前是否处于精瞄 */
    bool IsAimingWeapon() const
    {
        return RuntimeData.Aim.ReadAimState().bIsAiming;
    }

    /** @return 角色用于对齐枪口的世界目标 */
    FVector GetPoseAimTargetWorld() const
    {
        return RuntimeData.Aim.ReadAimState().PoseAimTargetWorld;
    }

    /** @return 当前激活主手装备 */
    UFUNCTION(BlueprintPure, Category = "BBB|装备")
    ABBBEquipment *GetHeldEquipment() const;

    /** @return 当前实际持有物品 */
    UFUNCTION(BlueprintPure, Category = "BBB|交互", meta = (DisplayName = "当前主手物品"))
    AActor *GetHeldItem() const
    {
        return RuntimeData.Interaction.ReadInteractionSelectionState().ActiveMainHandInstance;
    }

    /** @return 实际持有物品的外侧定义 */
    UBBBItemDefinition *GetHeldItemDefinition() const;

    /** 返回此角色当前外观可应用的穿戴物资格 */
    bool CanWearAppearance(FName ItemId) const;
    /** @return 实际持有真实物品的稳定身份 镜像为空 */
    FGuid GetHeldItemIdentity() const;
    /** @return 当前持有物品的基本使用序号 */
    int32 GetCharacterUseSerial() const;
    /** @return 当前使用对象 不构成主手关系 */
    UBBBConsumable *GetActiveConsumable() const;
    /** @return 实际持有真实物品的数量 镜像为零 */
    int32 GetHeldItemQuantity() const;

    /** @return 角色是否只执行网络镜像还原 */
    bool IsNetworkMirror() const;

    /** @return 角色是否拥有网络权威 */
    bool HasNetworkAuthority() const;

    /** @return 当前实际持有实例标识 */
    uint64 GetItemGeneration() const
    {
        return RuntimeData.Interaction.ReadInteractionSelectionState().ActiveGeneration;
    }

    /** @return 装备独立网络组件 */
    UBBBEquipmentNetworkComponent *GetEquipmentNetworkComponent() const;
    /** @return 角色所属的独立网络传输组件 */
    UBBBCharacterNetworkComponent *GetCharacterNetworkComponent() const
    {
        return CharacterNetworkComponent;
    }

    /**
     * 读取右手骨骼世界变换
     * @param OutTransform	有效时写入右手骨骼世界变换
     * @return 是否成功读取
     */
    bool TryGetRightHandWorldTransform(FTransform &OutTransform) const;

    /**
     * 将公开槽位名称映射到角色动画入口
     * @param SlotName	槽位名称
     * @return 已知槽位类别 未知时返回 Unknown
     */
    static EBBBCharacterMontageSlot ClassifyMontageSlot(FName SlotName);

    //// 运行时黑板

    /** 各领域共享这一份角色数据. Parse 保存待解析的请求和已解析的控制状态. */
    UPROPERTY(Transient)
    FBBBCharacterRuntimeData RuntimeData;

protected:
    //// 配置与网络组件

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ABBB|配置", meta = (DisplayName = "角色配置资产"))
    TObjectPtr<UBBBCharacterConfig> CharacterConfigAsset = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "ABBB|网络", meta = (DisplayName = "角色网络组件"))
    TObjectPtr<UBBBCharacterNetworkComponent> CharacterNetworkComponent;

    /** 装备独立网络传输组件 */
    UPROPERTY(VisibleAnywhere, Category = "ABBB|网络", meta = (DisplayName = "装备网络组件"))
    TObjectPtr<UBBBEquipmentNetworkComponent> EquipmentNetworkComponent;

private:
    //// 引擎物理组件

    /** 与角色网格绑定的局部物理受击组件 */
    UPROPERTY(VisibleAnywhere, Category = "BBB|物理", meta = (DisplayName = "物理受击"))
    TObjectPtr<UBBBCharacterHitReactionComponent> HitReaction;

    /** 局部受击的姿势恢复组件 */
    UPROPERTY(VisibleAnywhere, Category = "BBB|物理", meta = (DisplayName = "物理动画"))
    TObjectPtr<UPhysicalAnimationComponent> PhysicalAnimation;

    //// 身体表现与移动

    /** 协调布偶与局部物理表现 */
    FBBBCharacterPhysicalPresentationSystem  PhysicalPresentationSystem;
    /** 更新角色瞄准姿态 */
    FBBBCharacterAimSystem                   AimSystem;
    /** 将控制意图应用到角色与移动组件 */
    FBBBCharacterLocomotionSystem            LocomotionSystem;
    /** 处理攀爬等越障动作 */
    FBBBCharacterTraversalSystem             TraversalSystem;

    //// 生命与体力

    /** 维护生命阶段与救援状态 */
    FBBBCharacterLifeSystem                  LifeSystem;
    /** 维护体力消耗和恢复 */
    FBBBCharacterStaminaSystem               StaminaSystem;

    //// 物品与交互

    /** 维护背包与快捷栏选择 */
    FBBBCharacterItemSystem                  ItemSystem;
    /** 协调世界物品的领取与交付 */
    FBBBCharacterPickupSystem                PickupSystem;
    /** 确认本地观察方式并更新镜头 */
    FBBBCharacterCameraSystem                CameraSystem;
    /** 更新角色外观 */
    FBBBCharacterAppearanceSystem            AppearanceSystem;
    /** 维护实际持有关系和物品使用状态 */
    FBBBCharacterInteractionSystem           InteractionSystem;

    //// 输入解析与结果发布

    /** 消费固定输入槽位 将有效请求写入黑板 */
    FBBBCharacterParseSystem                 ParseSystem;
    /** 向动画实例发布本帧快照 */
    FBBBCharacterAnimationSystem             AnimationSystem;
    /** 观察业务结果并处理网络同步 */
    FBBBCharacterNetworkSystem               NetworkSystem;

    //// 帧调度

    /** 统一调度角色系统. 执行顺序见 Update 和 LateUpdate. */
    FBBBCharacterUpdatePipeline              CharacterUpdatePipeline;
};
