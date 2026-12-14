#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/BBBRifleParseSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/DomainData/Context/BBBRifleParseUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/Processors/BBBRifleParseProcessor.h"

void FBBBRifleParseSystem::Update(ABBBRifleEquipment &Equipment)
{
    // 这件装备跟随持有角色的控制权 解析时据此选择要读的输入
    FBBBRifleParseUpdateContext Context{Equipment.RuntimeData, !Equipment.IsMirror()};

    // 上下文只借用当前实例的黑板. 处理结束后由槽位和动作领域保留各自的数据.
    FBBBRifleParseProcessor::Update(Context);
}
