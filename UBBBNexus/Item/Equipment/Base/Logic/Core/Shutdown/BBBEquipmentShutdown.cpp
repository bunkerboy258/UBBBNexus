#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Shutdown/BBBEquipmentShutdown.h"

#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"

void FBBBEquipmentShutdown::Shutdown(ABBBEquipment &Equipment) const
{
    // 先让具体装备清理动作和动画 停掉 Tick 后它就不会再更新
    ShutdownInstance(Equipment);
    Equipment.SetActorTickEnabled(false);
}
