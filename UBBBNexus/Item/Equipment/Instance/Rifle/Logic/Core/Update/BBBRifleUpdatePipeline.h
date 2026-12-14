#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Update/BBBEquipmentUpdatePipeline.h"

class ABBBRifleEquipment;

/** 每帧按解析输入 -> 更新动作 -> 发布动画 -> 观察网络变化的顺序调度同一实例. */
class FBBBRifleUpdatePipeline final : public FBBBEquipmentUpdatePipeline
{
private:
    /**
     * 执行步枪固定更新顺序
     * @param Equipment	当前步枪
     * @return 无
     */
    virtual void UpdateInstance(ABBBEquipment &Equipment) const override;
};
