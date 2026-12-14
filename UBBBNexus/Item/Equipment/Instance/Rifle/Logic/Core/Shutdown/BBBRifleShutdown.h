#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Shutdown/BBBEquipmentShutdown.h"

class ABBBRifleEquipment;

/** 卸下时停止动作和动画 再清理尚未解析的输入 */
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
