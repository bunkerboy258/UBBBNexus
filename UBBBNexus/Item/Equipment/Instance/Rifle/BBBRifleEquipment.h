#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/BBBEquipmentInputState.h"
#include "BBBRifleEquipment.generated.h"

/** 步枪实例是角色与装备系统之间的入口. 公共请求在解析时转成实例包. 每帧由更新管线处理 RuntimeData. */
UCLASS(Blueprintable)
class ABBB_EVAC_API ABBBRifleEquipment final : public ABBBEquipment
{
    GENERATED_BODY()

public:
    /** @param Montage	人物动作 @param InOutStart	关联换弹时写入起点 @return 当前能否接入该动作 */
    bool ResolveCharacterActionStart(const UAnimMontage &Montage, double &InOutStart) const override;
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

    /** 提交只合并到固定槽位. 具体输入效果由本实例的 ParseProcessor 解析. */
    template<typename TPacket>
    void SubmitInput(TPacket &&Packet)
    {
        AccumulateEquipmentInput(RuntimeData.Parse.InputState, Packet);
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

    /** 由表现处理器派发实例蓝图事件 */
    friend class FBBBRiflePresentationProcessor;

    //~ Begin AActor Interface
    /** 每帧驱动一次实例更新管线 */
    virtual void Tick(float DeltaSeconds) override;
    //~ End AActor Interface

    //~ Begin ABBBEquipment Interface
    /** @return 实例初始化是否成功 */
    virtual bool InitializeRuntimeData() override;
    /** 结束实例运行并清理待处理输入 */
    virtual void ShutdownRuntimeData() override;

};
