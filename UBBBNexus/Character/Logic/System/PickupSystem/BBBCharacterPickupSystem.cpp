#include "BBBWork/UBBBNexus/Character/Logic/System/PickupSystem/BBBCharacterPickupSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PickupSystem/DomainData/Context/BBBCharacterPickupUpdateContext.h"
void FBBBCharacterPickupSystem::Initialize(ABBBCharacter &InCharacter, FBBBCharacterRuntimeData &InData, const FBBBCharacterPickupConfig &InConfig)
{
    Character = &InCharacter;
    Data = &InData;
    Config = &InConfig;
}
void FBBBCharacterPickupSystem::Update()
{
    if (Character && Data && Config)
    {
        FBBBCharacterPickupUpdateContext Context{*Character, *Data, *Config};
        Processor.Update(Context);
    }
}
void FBBBCharacterPickupSystem::Shutdown()
{
    if (Character && Data && Config)
    {
        // 角色离开时还可能有物品没有交付完 清理时需要用到当前的拾取记录
        FBBBCharacterPickupUpdateContext Context{*Character, *Data, *Config};
        Processor.Shutdown(Context);
    }
}
