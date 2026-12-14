#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/Core/Update/BBBRevolverUpdatePipeline.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/BBBRevolverEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ParseSystem/BBBRevolverParseSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/ActionSystem/BBBRevolverActionSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/AnimationSystem/BBBRevolverAnimationSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Revolver/Logic/System/NetworkSystem/BBBRevolverNetworkSystem.h"

void FBBBRevolverUpdatePipeline::UpdateInstance(ABBBEquipment &BaseEquipment) const
{
    auto &Equipment = static_cast<ABBBRevolverEquipment &>(BaseEquipment);
    // 先读本次收到的输入 动作处理完再更新动画和检查要发送的变化
    FBBBRevolverParseSystem::Update(Equipment);
    FBBBRevolverActionSystem::Update(Equipment);
    FBBBRevolverAnimationSystem::Update(Equipment);
    FBBBRevolverNetworkSystem::Update(Equipment);
}
