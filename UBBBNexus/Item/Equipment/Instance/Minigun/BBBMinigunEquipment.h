#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/RuntimeData/BBBMinigunRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/BBBEquipmentInputState.h"
#include "BBBMinigunEquipment.generated.h"

/** 转管机枪自己保存运行数据 收到角色的通用请求后转成自己的输入包 */
UCLASS(Blueprintable)
class ABBB_EVAC_API ABBBMinigunEquipment final : public ABBBEquipment
{
    GENERATED_BODY()

public:
    virtual bool IsMeshHidden() const override;
    /** @return 换弹和动作阻塞是否允许快捷消耗品打断 */
    virtual bool CanQuickUse() const override;
    ABBBMinigunEquipment();

    /**
     * 按转管机枪开火配置读取同一个枪口 不存在时正常返回失败
     * @param OutTransform	成功时写入枪口世界变换 失败时清为单位变换
     * @return 是否存在有效枪口
     */
    virtual bool TryGetMuzzleTransform(FTransform &OutTransform) const override;

    /** @param Loaded	当前弹量 @param Capacity	弹匣容量 @param bContinuous	连续弹药弧 @return 是否具有弹匣显示 */
    virtual bool ReadAmmoDisplay(int32 &Loaded, int32 &Capacity, bool &bContinuous) const override;

    /** 转管机枪唯一聚合黑板 */
    FBBBMinigunRuntimeData RuntimeData;

    /** 提交只合并到固定槽位. 具体输入效果由本实例的 ParseProcessor 解析. */
    template<typename TPacket>
    void SubmitInput(TPacket &&Packet)
    {
        AccumulateEquipmentInput(RuntimeData.Parse.InputState, Packet);
    }

    /** @return 当前弹匣内弹量 */
    UFUNCTION(BlueprintPure, Category = "BBB|转管机枪")
    int32 GetLoadedAmmo() const
    {
        return RuntimeData.Action.ReadMinigunActionState().LoadedAmmo;
    }

    /** @return 当前弹匣容量 */
    UFUNCTION(BlueprintPure, Category = "BBB|转管机枪")
    int32 GetAmmoCapacity() const
    {
        return RuntimeData.Action.ReadMinigunActionState().AmmoCapacity;
    }

    /** @return 当前是否正在换弹 */
    UFUNCTION(BlueprintPure, Category = "BBB|转管机枪")
    bool IsReloading() const override
    {
        return RuntimeData.Action.ReadMinigunActionState().bIsReloading;
    }

protected:
    /** @param MuzzleTransform	本次开火枪口世界变换 @return 无 */
    UFUNCTION(BlueprintNativeEvent, Category = "BBB|转管机枪")
    void EmitShot(const FTransform &MuzzleTransform);

    virtual void EmitShot_Implementation(const FTransform &MuzzleTransform);

private:

    friend class FBBBMinigunActionProcessor;

    virtual void Tick(float DeltaSeconds) override;
    virtual bool InitializeRuntimeData() override;
    virtual void ShutdownRuntimeData() override;

};
