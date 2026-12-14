#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/Core/Update/BBBRifleUpdatePipeline.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/BBBRifleParseSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/BBBRifleActionSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/BBBRifleAnimationSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/NetworkSystem/BBBRifleNetworkSystem.h"

void FBBBRifleUpdatePipeline::UpdateInstance(ABBBEquipment &BaseEquipment) const
{
    auto &Equipment = static_cast<ABBBRifleEquipment &>(BaseEquipment);
    // 按持有角色的控制身份选择输入来源. 本轮先解析 再更新动作.
    FBBBRifleParseSystem::Update(Equipment);
    // 解析器已写入本轮请求或镜像结果. 动作阶段统一维护实例状态.
    FBBBRifleActionSystem::Update(Equipment);
    // 动画与网络各自比较当前结果和自己的上次记录. 两者不互相消费事件.
    FBBBRifleAnimationSystem::Update(Equipment);
    FBBBRifleNetworkSystem::Update(Equipment);
}
