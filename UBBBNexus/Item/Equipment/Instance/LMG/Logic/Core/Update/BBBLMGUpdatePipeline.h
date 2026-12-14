#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Update/BBBEquipmentUpdatePipeline.h"

class ABBBLMGEquipment;

/** 每轮先解析输入并处理动作 动画和网络读取本轮的结果 */
class FBBBLMGUpdatePipeline final : public FBBBEquipmentUpdatePipeline
{
private:
    /**
     * 执行轻机枪固定更新顺序
     * @param Equipment	当前轻机枪
     * @return 无
     */
    virtual void UpdateInstance(ABBBEquipment &Equipment) const override;
};
