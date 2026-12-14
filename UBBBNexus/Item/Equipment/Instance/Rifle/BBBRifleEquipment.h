#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleEndContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleHideLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleShowLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/RemoteMessage/Equipment/FBBBRifleVisibilityRemoteMessagePacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/AuthorityFact/Equipment/FBBBRifleVisibilityAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleBeginActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleBeginContactLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleEndActionLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Input/LocalControl/Equipment/FBBBRifleEndContactLocalControlPacket.h"
#include "BBBRifleEquipment.generated.h"

struct FBBBRifleEquipLocalControlPacket;
struct FBBBRifleEquipAuthorityFactPacket;
struct FBBBRiflePrimaryLocalControlPacket;
struct FBBBRifleSecondaryLocalControlPacket;
struct FBBBRifleBlockFireLocalControlPacket;
struct FBBBRifleAllowFireLocalControlPacket;
struct FBBBRifleLoadAmmoLocalControlPacket;
struct FBBBRifleInterruptReloadLocalControlPacket;
struct FBBBRifleFireRemoteMessagePacket;
struct FBBBRifleReloadStartRemoteMessagePacket;
struct FBBBRifleReloadEndRemoteMessagePacket;
struct FBBBRifleFireAuthorityFactPacket;
struct FBBBRifleReloadStartAuthorityFactPacket;
struct FBBBRifleReloadEndAuthorityFactPacket;

/** 步枪实例是角色与装备系统之间的入口. 公共请求经 QueueInput 转成实例包. 每帧由更新管线处理 RuntimeData. */
UCLASS(Blueprintable)
class ABBB_EVAC_API ABBBRifleEquipment final : public ABBBEquipment
{
    GENERATED_BODY()

public:
    /** @return 当前黑板是否要求隐藏装备网格 */
    virtual bool IsMeshHidden() const override;
    /** @return 换弹和动作阻塞是否允许快捷消耗品打断 */
    virtual bool CanQuickUse() const override;

    /** 创建实例网络组件并配置 Tick */
    ABBBRifleEquipment();

    /**
     * 按步枪开火配置读取同一个枪口 不存在时正常返回失败
     * @param OutTransform	成功时写入枪口世界变换 失败时清为单位变换
     * @return 是否存在有效枪口
     */
    virtual bool TryGetMuzzleTransform(FTransform &OutTransform) const override;

    /**
     * 提供界面需要的当前计数与显示方式.
     * @param Loaded		当前显示值
     * @param Capacity		显示上限
     * @param bContinuous	是否使用连续弧形显示
     * @return 显示上限是否有效
     */
    virtual bool ReadAmmoDisplay(int32 &Loaded, int32 &Capacity, bool &bContinuous) const override;

    //// 实例数据与外部输入

    /** 每个实例独占的黑板. 读状态从这里进入. 看本帧执行顺序请从 UpdateInstance 进入. */
    FBBBRifleRuntimeData RuntimeData;

    /**
     * 按包类型选择 QueueInput 重载. 本次调用只入槽 后续由 ParseSystem 消费.
     * @param Packet	待提交的输入包
     * @return 无 先记录输入 等解析时处理
     */
    template<typename TPacket>
    void SubmitInput(TPacket &&Packet)
    {
        QueueInput(Forward<TPacket>(Packet));
    }

    /** @return 当前弹匣内弹量 */
    UFUNCTION(BlueprintPure, Category = "BBB|步枪")
    int32 GetLoadedAmmo() const
    {
        return RuntimeData.Action.ReadRifleActionState().LoadedAmmo;
    }

    /** @return 当前弹匣容量 */
    UFUNCTION(BlueprintPure, Category = "BBB|步枪")
    int32 GetAmmoCapacity() const
    {
        return RuntimeData.Action.ReadRifleActionState().AmmoCapacity;
    }

    /** @return 当前是否正在换弹 */
    UFUNCTION(BlueprintPure, Category = "BBB|步枪")
    bool IsReloading() const override
    {
        return RuntimeData.Action.ReadRifleActionState().bIsReloading;
    }

protected:
    /** @param MuzzleTransform	本次开火枪口世界变换 @return 无 */
    UFUNCTION(BlueprintNativeEvent, Category = "BBB|步枪")
    void EmitShot(const FTransform &MuzzleTransform);

    /** 蓝图事件的默认实现. 仅作为表现回调. */
    virtual void EmitShot_Implementation(const FTransform &MuzzleTransform);

private:

    //// 显隐输入. 公共包由虚函数接收 具体包由解析器入槽

    virtual void QueueInput(FBBBEquipmentVisibilityAuthorityFactPacket<> Packet) override;
    void QueueInput(FBBBRifleVisibilityAuthorityFactPacket Packet);
    virtual void QueueInput(FBBBEquipmentVisibilityRemoteMessagePacket<> Packet) override;
    void QueueInput(FBBBRifleVisibilityRemoteMessagePacket Packet);
    virtual void QueueInput(FBBBEquipmentShowLocalControlPacket<> Packet) override;
    void QueueInput(FBBBRifleShowLocalControlPacket Packet);
    virtual void QueueInput(FBBBEquipmentHideLocalControlPacket<> Packet) override;
    void QueueInput(FBBBRifleHideLocalControlPacket Packet);

    //// 公共动作区间. 传递通知编号 实例包的 CanApply 拒绝不支持的区间

    virtual void QueueInput(FBBBEquipmentBeginActionLocalControlPacket<> Packet) override;
    void QueueInput(FBBBRifleBeginActionLocalControlPacket Packet);
    virtual void QueueInput(FBBBEquipmentBeginContactLocalControlPacket<> Packet) override;
    void QueueInput(FBBBRifleBeginContactLocalControlPacket Packet);
    virtual void QueueInput(FBBBEquipmentEndActionLocalControlPacket<> Packet) override;
    void QueueInput(FBBBRifleEndActionLocalControlPacket Packet);
    virtual void QueueInput(FBBBEquipmentEndContactLocalControlPacket<> Packet) override;
    void QueueInput(FBBBRifleEndContactLocalControlPacket Packet);

    //// 保留基类重载 并接收装备动画通知

    using ABBBEquipment::QueueInput;
    virtual void QueueInput(FBBBEquipmentBlockFireLocalControlPacket<> Packet) override;
    virtual void QueueInput(FBBBEquipmentAllowFireLocalControlPacket<> Packet) override;
    virtual void QueueInput(FBBBEquipmentLoadAmmoLocalControlPacket<> Packet) override;
    virtual void QueueInput(FBBBEquipmentInterruptReloadLocalControlPacket<> Packet) override;

    /** 允许动作处理器调用实例表现事件 */
    friend class FBBBRifleActionProcessor;

    //~ Begin AActor Interface
    /** 每帧驱动一次实例更新管线 */
    virtual void Tick(float DeltaSeconds) override;
    //~ End AActor Interface

    //~ Begin ABBBEquipment Interface
    /** @return 实例初始化是否成功 */
    virtual bool InitializeRuntimeData() override;
    /** 结束实例运行并清理待处理输入 */
    virtual void ShutdownRuntimeData() override;
    //~ End ABBBEquipment Interface

    //// 从基类操作转入实例请求

    virtual void QueueInput(FBBBEquipmentEquipLocalControlPacket<> Packet) override;
    virtual void QueueInput(FBBBEquipmentEquipAuthorityFactPacket<> Packet) override;
    virtual void QueueInput(FBBBEquipmentPrimaryLocalControlPacket<> Packet) override;
    virtual void QueueInput(FBBBEquipmentSecondaryLocalControlPacket<> Packet) override;

    //// 本机请求与挂接结果

    void QueueInput(FBBBRifleEquipLocalControlPacket Packet);
    void QueueInput(FBBBRifleEquipAuthorityFactPacket Packet);
    void QueueInput(FBBBRiflePrimaryLocalControlPacket Packet);
    void QueueInput(FBBBRifleSecondaryLocalControlPacket Packet);
    void QueueInput(FBBBRifleBlockFireLocalControlPacket Packet);
    void QueueInput(FBBBRifleAllowFireLocalControlPacket Packet);
    void QueueInput(FBBBRifleLoadAmmoLocalControlPacket Packet);
    void QueueInput(FBBBRifleInterruptReloadLocalControlPacket Packet);

    //// 控制端上报的动作消息

    void QueueInput(FBBBRifleFireRemoteMessagePacket Packet);
    void QueueInput(FBBBRifleReloadStartRemoteMessagePacket Packet);
    void QueueInput(FBBBRifleReloadEndRemoteMessagePacket Packet);

    //// 权威端下发的动作结果

    void QueueInput(FBBBRifleFireAuthorityFactPacket Packet);
    void QueueInput(FBBBRifleReloadStartAuthorityFactPacket Packet);
    void QueueInput(FBBBRifleReloadEndAuthorityFactPacket Packet);
};
