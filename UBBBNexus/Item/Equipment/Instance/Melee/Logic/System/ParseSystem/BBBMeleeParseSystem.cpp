#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ParseSystem/BBBMeleeParseSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/BBBMeleeEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Config/BBBMeleeDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ParseSystem/DomainData/Context/BBBMeleeParseUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ParseSystem/Processors/BBBMeleeParseProcessor.h"
void FBBBMeleeParseSystem::Update(ABBBMeleeEquipment &Equipment)
{
    // 这件装备跟随持有角色的控制权 解析时据此选择要读的输入
    FBBBMeleeParseUpdateContext Context{Equipment.RuntimeData, !Equipment.IsMirror()};

    FBBBMeleeParseProcessor::Update(Context);
}
