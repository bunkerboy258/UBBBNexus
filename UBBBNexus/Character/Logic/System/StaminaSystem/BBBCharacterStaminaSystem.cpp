#include "BBBWork/UBBBNexus/Character/Logic/System/StaminaSystem/BBBCharacterStaminaSystem.h"

#include "BBBWork/UBBBNexus/Character/Logic/System/StaminaSystem/DomainData/Context/BBBCharacterStaminaUpdateContext.h"

void FBBBCharacterStaminaSystem::Initialize(ABBBCharacter &InCharacter, FBBBCharacterRuntimeData &InData,
                                            const UBBBCharacterConfig &InConfig)
{
    Character = &InCharacter;
    Data = &InData;
    Config = &InConfig;
}

void FBBBCharacterStaminaSystem::Update()
{
    if (!Character || !Data || !Config)
    {
        return;
    }
    // 用这名角色自己的体力记录和配置计算本轮变化
    FBBBCharacterStaminaUpdateContext Context{*Character, *Data, *Config};
    Processor.Update(Context);
}
