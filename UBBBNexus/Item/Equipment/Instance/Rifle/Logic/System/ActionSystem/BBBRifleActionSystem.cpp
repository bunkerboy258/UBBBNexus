#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/BBBRifleActionSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/Context/BBBRifleActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleEquipProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleMirrorProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRiflePrimaryActionProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleReloadProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleActionLifecycleProcessor.h"

void FBBBRifleActionSystem::Update(ABBBRifleEquipment &Equipment)
{
    auto *Character = Cast<ABBBCharacter>(Equipment.GetOwner());
    auto *Mesh = Equipment.GetEquipmentSkeletalMesh();
    auto *Definition = Cast<UBBBRifleDefinition>(Equipment.GetDefinition());
    auto *World = Equipment.GetWorld();
    // 依赖未就绪时跳过本轮. 不把缺失的对象传入引用上下文.
    if (!(Character && Mesh && Definition && World))
    {
        return;
    }
    // 房主也可能在更新别人的装备 这里按持有者的控制权决定谁来推进动作
    FBBBRifleActionUpdateContext Context{Equipment, *Character, *Mesh, *Definition, Equipment.RuntimeData, *World, !Equipment.IsMirror()};

    Update(Context);
}

void FBBBRifleActionSystem::Update(FBBBRifleActionUpdateContext &Context)
{
    FBBBRifleEquipProcessor::Update(Context);

    if (Context.bCausal)
    {
        // 先应用动画通知带来的许可变化. 换弹开始后 主动作会读到新的状态.
        FBBBRiflePrimaryActionProcessor::UpdatePermission(Context);
        FBBBRifleReloadProcessor::Update(Context);
        FBBBRiflePrimaryActionProcessor::Update(Context);
    }
    else
    {
        FBBBRifleMirrorProcessor::Update(Context);
    }

    FBBBRifleActionLifecycleProcessor::FinishFrame(Context);
}
