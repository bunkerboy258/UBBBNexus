#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Shutdown/BBBEquipmentShutdown.h"

class ABBBShotgunEquipment;

/** 卸下时停止动作和动画 再清理尚未解析的输入 */
class FBBBShotgunShutdown final : public FBBBEquipmentShutdown
{
private:
    /**
     * 停止霰弹枪行为与动画并清空输入
     * @param Equipment	待收束的霰弹枪
     * @return 无
     */
    virtual void ShutdownInstance(ABBBEquipment &Equipment) const override;
};
