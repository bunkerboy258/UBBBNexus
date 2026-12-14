#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Shutdown/BBBEquipmentShutdown.h"

class ABBBRifleEquipment;

/** 结束当前持有周期. 先停止动作与动画 再清空可能由结束通知写入的输入. */
class FBBBRifleShutdown final : public FBBBEquipmentShutdown
{
private:
    /**
     * 停止步枪行为与动画并清空输入
     * @param Equipment	待收束的步枪
     * @return 无
     */
    virtual void ShutdownInstance(ABBBEquipment &Equipment) const override;
};
