#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/Core/Shutdown/BBBRifleShutdown.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleActionLifecycleProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/Processors/BBBRifleParseProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/BBBRifleAnimationSystem.h"

void FBBBRifleShutdown::ShutdownInstance(ABBBEquipment &BaseEquipment) const
{
    auto &Equipment = static_cast<ABBBRifleEquipment &>(BaseEquipment);
    // 先撤销跨帧动作标记 再停止本实例的动画表现.
    FBBBRifleActionLifecycleProcessor::Stop(Equipment.RuntimeData);
    FBBBRifleAnimationSystem::Stop(Equipment);
    // 停止动画时可能马上收到结束通知 所以最后才清空输入
    FBBBRifleParseProcessor::Clear(Equipment.RuntimeData);
}
