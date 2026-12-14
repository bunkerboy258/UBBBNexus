#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/BBBCharacterLifeSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/Context/BBBCharacterLifeUpdateContext.h"

void FBBBCharacterLifeSystem::Initialize(ABBBCharacter &InCharacter, FBBBCharacterRuntimeData &InData,
                                         const UBBBCharacterConfig &InConfig)
{
    Character = &InCharacter;
    Data = &InData;
    Config = &InConfig;
    FBBBCharacterLifeUpdateContext Context{*Character, *Data, *Config};
    Processor.Initialize(Context);
}

void FBBBCharacterLifeSystem::Update()
{
    if (!Character || !Data || !Config)
    {
        return;
    }
    FBBBCharacterLifeUpdateContext Context{*Character, *Data, *Config};
    // 镜像先接收对方的救援进度 本机再分别处理施救和被救的操作
    MirrorProcessor.Update(Context);
    CandidateProcessor.Update(Context);
    HelperProcessor.Update(Context);
    TargetProcessor.Update(Context);
    EnvironmentProcessor.Update(Context);
    Processor.Update(Context);
}
