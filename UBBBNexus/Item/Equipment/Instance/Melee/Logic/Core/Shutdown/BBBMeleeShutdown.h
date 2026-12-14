#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Shutdown/BBBEquipmentShutdown.h"
class ABBBMeleeEquipment;
/** 卸下时停止动作和动画 再清理尚未解析的输入 */
class FBBBMeleeShutdown final : public FBBBEquipmentShutdown
{
private:
    /** @param Equipment	正在卸下的装备 @return 无 */
    virtual void ShutdownInstance(ABBBEquipment &Equipment) const override;
};
