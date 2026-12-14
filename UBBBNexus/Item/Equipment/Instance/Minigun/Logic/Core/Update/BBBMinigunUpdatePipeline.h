#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Update/BBBEquipmentUpdatePipeline.h"

class ABBBMinigunEquipment;

/** 每轮先解析输入并处理动作 动画和网络读取本轮的结果 */
class FBBBMinigunUpdatePipeline final : public FBBBEquipmentUpdatePipeline
{
private:
    /**
     * 执行转管机枪固定更新顺序
     * @param Equipment	当前转管机枪
     * @return 无
     */
    virtual void UpdateInstance(ABBBEquipment &Equipment) const override;
};
