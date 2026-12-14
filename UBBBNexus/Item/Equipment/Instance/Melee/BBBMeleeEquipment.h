#pragma once
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/RuntimeData/BBBMeleeRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Input/BBBEquipmentInputState.h"
#include "BBBMeleeEquipment.generated.h"

/** 近战装备自己保存运行数据 收到角色的通用请求后转成自己的输入包 */
UCLASS(Blueprintable, meta = (DisplayName = "近战装备"))
class ABBB_EVAC_API ABBBMeleeEquipment final : public ABBBEquipment
{
    GENERATED_BODY()
public:
    virtual bool IsMeshHidden() const override;
    /** @return 当前是否已经结束攻击动作 */
    virtual bool CanSwitch() const override;
    /** @return 无 构造近战装备并建立更新时序 */
    ABBBMeleeEquipment();
    /** 提交只合并到固定槽位. 具体输入效果由本实例的 ParseProcessor 解析. */
    template<typename TPacket>
    void SubmitInput(TPacket &&Packet)
    {
        AccumulateEquipmentInput(RuntimeData.Parse.InputState, Packet);
    }

    /** 近战唯一聚合黑板 */
    FBBBMeleeRuntimeData RuntimeData;
    /** @return 当前攻击序号 */
    UFUNCTION(BlueprintPure, Category = "BBB|近战", meta = (DisplayName = "攻击序号"))
    int32 GetAttackSequence() const;
    /** @return 当前伤害窗口是否开启 */
    UFUNCTION(BlueprintPure, Category = "BBB|近战", meta = (DisplayName = "伤害窗口开启"))
    bool IsContactOpen() const;
    /** @return 已成立命中数 */
    UFUNCTION(BlueprintPure, Category = "BBB|近战", meta = (DisplayName = "累计命中数"))
    int32 GetHitCount() const;
private:

    virtual void Tick(float DeltaSeconds) override;
    virtual bool InitializeRuntimeData() override;
    virtual void ShutdownRuntimeData() override;

};
