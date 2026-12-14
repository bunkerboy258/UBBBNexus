#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/NetworkSystem/BBBPistolNetworkSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/BBBPistolEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Config/BBBPistolDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/NetworkSystem/DomainData/Context/BBBPistolNetworkUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Pistol/Logic/System/NetworkSystem/Processors/BBBPistolNetworkProcessor.h"

void FBBBPistolNetworkSystem::Update(ABBBPistolEquipment &Equipment)
{
    auto *Character = Cast<ABBBCharacter>(Equipment.GetOwner());
    if (!(Character))
    {
        return;
    }
    FBBBPistolNetworkUpdateContext Context{Equipment, *Character, Equipment.RuntimeData, !Equipment.IsMirror()};

    const auto *Owner = Cast<ABBBCharacter>(Equipment.GetOwner());
    const bool bAuthority = Owner && Owner->HasNetworkAuthority();
    // 本机操作需要上报或直接分发 房主还要转发其他玩家的结果
    // 客机上的镜像到这里就不再往外发
    if (Context.bCausal && bAuthority)
    {
        FBBBPistolNetworkProcessor::Update(Context);
        return;
    }

    if (Context.bCausal && !bAuthority)
    {
        FBBBPistolNetworkProcessor::Update(Context);
        return;
    }

    if (!Context.bCausal && bAuthority)
    {
        FBBBPistolNetworkProcessor::Update(Context);
    }
}
