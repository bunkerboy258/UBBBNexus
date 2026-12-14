#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/Core/Update/BBBSniperUpdatePipeline.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/BBBSniperEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ParseSystem/BBBSniperParseSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/ActionSystem/BBBSniperActionSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/AnimationSystem/BBBSniperAnimationSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Sniper/Logic/System/NetworkSystem/BBBSniperNetworkSystem.h"

void FBBBSniperUpdatePipeline::UpdateInstance(ABBBEquipment &BaseEquipment) const
{
    auto &Equipment = static_cast<ABBBSniperEquipment &>(BaseEquipment);
    // 先读本次收到的输入 动作处理完再更新动画和检查要发送的变化
    FBBBSniperParseSystem::Update(Equipment);
    FBBBSniperActionSystem::Update(Equipment);
    FBBBSniperAnimationSystem::Update(Equipment);
    FBBBSniperNetworkSystem::Update(Equipment);
}
