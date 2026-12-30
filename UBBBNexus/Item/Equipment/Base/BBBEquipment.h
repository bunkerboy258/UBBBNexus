#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/BBBEquipmentInputState.h"
#include "BBBEquipment.generated.h"

class UBBBEquipmentAnimInstance;
class UAnimInstance;
class UAnimMontage;
class UBBBEquipmentDefinition;
class UArrowComponent;
class USkeletalMeshComponent;
class FBBBEquipmentInitializer;
class FBBBEquipmentUpdatePipeline;
class UBBBEquipmentNetworkComponent;
/** 装备的公共 Actor 角色通过它查询持有状态和提交输入 具体动作留给各个实例 */
UCLASS(Abstract, BlueprintType)
class ABBB_EVAC_API ABBBEquipment : public AActor
{
    GENERATED_BODY()

public:
    /** @return 网格隐藏事实 */
    virtual bool IsMeshHidden() const PURE_VIRTUAL(ABBBEquipment::IsMeshHidden, return false;);
    ABBBEquipment();

    /** @param Montage	人物动作 @param InOutStart	关联装备操作时改为该次操作的起始时刻 @return 动作请求是否仍然有效 */
    virtual bool ResolveCharacterActionStart(const UAnimMontage &Montage, double &InOutStart) const
    {
        return true;
    }

    /** @return 当前装备是否允许主动切换或解除装备 */
    virtual bool CanSwitch() const;

    /** @return 当前装备是否允许快捷消耗品临时打断 */
    virtual bool CanQuickUse() const;

    /** @return 装备继承的世界空间移动速度 单位为厘米每秒 */
    virtual FVector GetVelocity() const override;

    /** 装备开始运行时初始化自身 @return 无 */
    virtual void BeginPlay() override;

    /** @return 装备配置标识 */
    FName GetEquipmentId() const;

    /** @return 装备静态配置 */
    UBBBEquipmentDefinition *GetDefinition() const
    {
        return Definition;
    }

    /** @return 装备自身是否完成初始化 */
    bool IsInitialized() const
    {
        return bInitialized;
    }

    /**
     * 读取装备挂接偏移
     * @param OutOffset	有效时写入挂接偏移
     * @return 是否具有有效配置
     */
    bool TryGetAttachmentOffset(FTransform &OutOffset) const;

    /** @return 角色应链接的动画层类型 */
    TSubclassOf<UAnimInstance> GetCharacterAnimationLayerClass() const;

    /** @return 持有角色当前是否只执行镜像还原 */
    bool IsMirror() const;

    /** @return 当前是否是持有者的激活装备 */
    bool IsEquipped() const;

    /** @return 装备骨骼网格 */
    USkeletalMeshComponent *GetEquipmentSkeletalMesh() const;

    /**
     * 尝试读取装备提供的枪口世界变换 不具备枪口时正常返回失败
     * @param OutTransform	成功时写入枪口世界变换 失败时清为单位变换
     * @return 是否存在有效枪口
     */
    virtual bool TryGetMuzzleTransform(FTransform &OutTransform) const;

    /**
     * 读取供玩家界面展示的弹匣结果
     * @param Loaded	当前弹量
     * @param Capacity	弹匣容量
     * @param bContinuous	是否使用连续弹药弧
     * @return 装备是否提供弹匣显示
     */
    virtual bool ReadAmmoDisplay(int32 &Loaded, int32 &Capacity, bool &bContinuous) const;

    /** @return 是否处于真实换弹流程 */
    virtual bool IsReloading() const
    {
        return false;
    }

    /** @return 装备动画实例 */
    UBBBEquipmentAnimInstance *GetEquipmentAnimationInstance() const;

    /** 提交只合并到固定槽位. 具体输入效果由本实例的 ParseProcessor 解析. */
    template<typename TPacket>
    void SubmitInput(TPacket &&Packet)
    {
        check(CommonInput);
        AccumulateEquipmentInput(*CommonInput, Packet);
    }

    /** @return 装备自身的网络协议组件 */
    UBBBEquipmentNetworkComponent *GetNetworkComponent() const;

    /** @param EndPlayReason 结束原因 @return 无 */
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    FBBBEquipmentInputState *CommonInput = nullptr;

    friend class FBBBEquipmentInitializer;
    friend class FBBBEquipmentUpdatePipeline;

protected:
    /** 具体实例构造完成后绑定自己黑板中的公共部分. 基类不拥有第二份输入数据. */
    void BindInputState(FBBBEquipmentInputState &State)
    {
        CommonInput = &State;
    }

    /** 初始化具体装备状态 @return 是否初始化成功 */
    virtual bool InitializeRuntimeData() PURE_VIRTUAL(ABBBEquipment::InitializeRuntimeData, return false;);

    /** @return 无 通过具体关闭类收束自身 */
    virtual void ShutdownRuntimeData() PURE_VIRTUAL(ABBBEquipment::ShutdownRuntimeData, );

    /** 由具体装备根创建自己的协议组件 */
    UPROPERTY(VisibleAnywhere, Category = "BBB|装备", meta = (DisplayName = "装备协议组件"))
    TObjectPtr<UBBBEquipmentNetworkComponent> NetworkComponent = nullptr;

private:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|装备", meta = (AllowPrivateAccess = "true", DisplayName = "定义资产"))
    TObjectPtr<UBBBEquipmentDefinition> Definition = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BBB|装备", meta = (AllowPrivateAccess = "true", DisplayName = "装备根组件"))
    TObjectPtr<UArrowComponent> EquipmentRoot = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BBB|装备", meta = (AllowPrivateAccess = "true", DisplayName = "装备骨骼网格组件"))
    TObjectPtr<USkeletalMeshComponent> EquipmentSkeletalMesh = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UBBBEquipmentAnimInstance> EquipmentAnimationInstance = nullptr;

    /** 装备初始化结果 */
    UPROPERTY(Transient)
    bool bInitialized = false;
};
