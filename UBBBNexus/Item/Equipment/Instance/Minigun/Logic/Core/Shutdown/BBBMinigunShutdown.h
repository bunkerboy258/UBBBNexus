#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Shutdown/BBBEquipmentShutdown.h"

class ABBBMinigunEquipment;

/** 卸下时停止动作和动画 再清理尚未解析的输入 */
class FBBBMinigunShutdown final : public FBBBEquipmentShutdown
{
private:
    /**
     * 停止转管机枪行为与动画并清空输入
     * @param Equipment	待收束的转管机枪
     * @return 无
     */
    virtual void ShutdownInstance(ABBBEquipment &Equipment) const override;
};
