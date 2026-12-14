#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Update/BBBEquipmentUpdatePipeline.h"
class ABBBMeleeEquipment;
/** 每轮先解析输入并处理动作 动画和网络读取本轮的结果 */
class FBBBMeleeUpdatePipeline final : public FBBBEquipmentUpdatePipeline
{
private:
    /** @param Equipment	本轮更新的装备 @return 无 */
    virtual void UpdateInstance(ABBBEquipment &Equipment) const override;
};
