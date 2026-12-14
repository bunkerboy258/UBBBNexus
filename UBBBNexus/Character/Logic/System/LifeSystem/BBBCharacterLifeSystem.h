#pragma once

#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/Processors/BBBCharacterLifeProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/Processors/BBBCharacterEnvironmentProcessor.h"

#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/Processors/BBBCharacterRescueCandidateProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/Processors/BBBCharacterRescueHelperProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/Processors/BBBCharacterRescueTargetProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/Processors/BBBCharacterRescueMirrorProcessor.h"

class ABBBCharacter;
class UBBBCharacterConfig;
struct FBBBCharacterRuntimeData;

/** 更新救援和环境接触 最后由生命处理器统一更新血量和角色阶段 */
class FBBBCharacterLifeSystem final
{
  private:
    friend class FBBBCharacterInitializer;
    friend class FBBBCharacterUpdatePipeline;

    /**

     * @param InCharacter	角色

     * @param InData	聚合黑板

     * @param InConfig	配置

     * @return 无

     */
    void Initialize(ABBBCharacter &InCharacter, FBBBCharacterRuntimeData &InData, const UBBBCharacterConfig &InConfig);

    /** @return 无 */
    void Update();

    /** 当前角色 */
    ABBBCharacter *Character = nullptr;

    /** 聚合黑板 */
    FBBBCharacterRuntimeData *Data = nullptr;

    /** 静态配置 */
    const UBBBCharacterConfig *Config = nullptr;

    /** 生命结算处理器 */
    FBBBCharacterLifeProcessor Processor;
    /** 环境接触与持续伤害输入 */
    FBBBCharacterEnvironmentProcessor EnvironmentProcessor;
    FBBBCharacterRescueCandidateProcessor CandidateProcessor;
    FBBBCharacterRescueHelperProcessor HelperProcessor;
    FBBBCharacterRescueTargetProcessor TargetProcessor;
    FBBBCharacterRescueMirrorProcessor MirrorProcessor;

};
