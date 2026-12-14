#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Shutdown/BBBEquipmentShutdown.h"

class ABBBSniperEquipment;

/** 卸下时停止动作和动画 再清理尚未解析的输入 */
class FBBBSniperShutdown final : public FBBBEquipmentShutdown
{
private:
    /**
     * 停止狙击枪行为与动画并清空输入
     * @param Equipment	待收束的狙击枪
     * @return 无
     */
    virtual void ShutdownInstance(ABBBEquipment &Equipment) const override;
};
