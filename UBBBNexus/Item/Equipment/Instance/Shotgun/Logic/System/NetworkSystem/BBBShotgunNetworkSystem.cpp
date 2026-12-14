#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/NetworkSystem/BBBShotgunNetworkSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/BBBShotgunEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Config/BBBShotgunDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/NetworkSystem/DomainData/Context/BBBShotgunNetworkUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Shotgun/Logic/System/NetworkSystem/Processors/BBBShotgunNetworkProcessor.h"

void FBBBShotgunNetworkSystem::Update(ABBBShotgunEquipment &Equipment)
{
    auto *Character = Cast<ABBBCharacter>(Equipment.GetOwner());
    if (!(Character))
    {
        return;
    }
    FBBBShotgunNetworkUpdateContext Context{Equipment, *Character, Equipment.RuntimeData, !Equipment.IsMirror()};

    const auto *Owner = Cast<ABBBCharacter>(Equipment.GetOwner());
    const bool bAuthority = Owner && Owner->HasNetworkAuthority();
    // 本机操作需要上报或直接分发 房主还要转发其他玩家的结果
    // 客机上的镜像到这里就不再往外发
    if (Context.bCausal && bAuthority)
    {
        FBBBShotgunNetworkProcessor::Update(Context);
        return;
    }

    if (Context.bCausal && !bAuthority)
    {
        FBBBShotgunNetworkProcessor::Update(Context);
        return;
    }

    if (!Context.bCausal && bAuthority)
    {
        FBBBShotgunNetworkProcessor::Update(Context);
    }
}
