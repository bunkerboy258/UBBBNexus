#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Shutdown/BBBEquipmentShutdown.h"

class ABBBPistolEquipment;

/** 卸下时停止动作和动画 再清理尚未解析的输入 */
class FBBBPistolShutdown final : public FBBBEquipmentShutdown
{
private:
    /**
     * 停止手枪行为与动画并清空输入
     * @param Equipment	待收束的手枪
     * @return 无
     */
    virtual void ShutdownInstance(ABBBEquipment &Equipment) const override;
};
