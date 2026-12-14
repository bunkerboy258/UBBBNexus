#include "BBBWork/UBBBNexus/Character/Logic/System/ItemSystem/BBBCharacterItemSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ItemSystem/DomainData/Context/BBBCharacterItemUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/Config/Item/BBBCharacterItemConfig.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/BBBCharacterRuntimeData.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"

void FBBBCharacterItemSystem::Initialize(ABBBCharacter &InCharacter,
    FBBBCharacterRuntimeData &InRuntimeData, const FBBBCharacterItemConfig &Config)
{
    Character = &InCharacter;
    RuntimeData = &InRuntimeData;
    ItemConfig = &Config;
}

void FBBBCharacterItemSystem::Update()
{
    if (!Character || !RuntimeData || !ItemConfig)
    {
        return;
    }
    FBBBCharacterItemUpdateContext Context{*Character, *RuntimeData, *ItemConfig};
    // 先处理位置变化和新物品入包 再按操作后的格子内容决定主手目标
    InventoryProcessor.Update(Context);
    AcquisitionProcessor.Update(Context);
    BarProcessor.Update(Context);
    LifecycleProcessor.Update(Context);
}

void FBBBCharacterItemSystem::Shutdown()
{
    if (!Character || !RuntimeData || !ItemConfig)
    {
        return;
    }
    FBBBCharacterItemUpdateContext Context{*Character, *RuntimeData, *ItemConfig};
    LifecycleProcessor.Shutdown(Context);
    BarProcessor.Shutdown(Context);
}
