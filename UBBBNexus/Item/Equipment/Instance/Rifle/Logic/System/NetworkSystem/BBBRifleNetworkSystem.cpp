#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/NetworkSystem/BBBRifleNetworkSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/NetworkSystem/DomainData/Context/BBBRifleNetworkUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/NetworkSystem/Processors/BBBRifleNetworkProcessor.h"

void FBBBRifleNetworkSystem::Update(ABBBRifleEquipment &Equipment)
{
    auto *Character = Cast<ABBBCharacter>(Equipment.GetOwner());
    if (!(Character))
    {
        return;
    }
    FBBBRifleNetworkUpdateContext Context{Equipment, *Character, Equipment.RuntimeData, !Equipment.IsMirror()};

    const auto *Owner = Cast<ABBBCharacter>(Equipment.GetOwner());
    const bool bAuthority = Owner && Owner->HasNetworkAuthority();
    // 本机操作需要上报或直接分发 房主还要转发其他玩家的结果
    // 客机上的镜像到这里就不再往外发
    // 本机控制的权威实例发布自身结果.
    if (Context.bCausal && bAuthority)
    {
        FBBBRifleNetworkProcessor::Update(Context);
        return;
    }

    // 本机控制的非权威实例向房主上报.
    if (Context.bCausal && !bAuthority)
    {
        FBBBRifleNetworkProcessor::Update(Context);
        return;
    }

    // 房主观察远端角色的镜像结果并分发. 客机镜像没有发送职责.
    if (!Context.bCausal && bAuthority)
    {
        FBBBRifleNetworkProcessor::Update(Context);
    }
}
