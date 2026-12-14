#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterGetUpAnimationProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterLifeAnimationProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterAnimationLayerProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterAnimationMontageProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterAnimationActionProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterAnimationFactProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterMuzzleProcessor.h"

#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterRecoilProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AnimationSystem/Processors/BBBCharacterWeaponHandlingProcessor.h"

class ABBBCharacter;
struct FBBBCharacterRuntimeData;
struct FBBBCharacterAnimationConfig;
class FBBBCharacterInitializer;
class USkeletalMeshComponent;

/** 移动结束后整理角色的动画数据 并把这次更新的结果交给动画实例 */
class ABBB_EVAC_API FBBBCharacterAnimationSystem final
{
public:
    /** @return 无 整理动作和姿势后一次写入动画实例 */
    void Update();

private:
    friend class FBBBCharacterInitializer;

    /**
     * 初始化动画系统依赖与配置
     * @param InCharacter		角色
     * @param InRuntimeData		角色运行时数据
     * @param InCharacterMesh	角色骨骼网格组件
     * @param InAnimationConfig	动画配置
     * @return 无
     */
    void Initialize(
        ABBBCharacter &InCharacter,
        FBBBCharacterRuntimeData &InRuntimeData,
        USkeletalMeshComponent &InCharacterMesh,
        const FBBBCharacterAnimationConfig &InAnimationConfig);

    ABBBCharacter *Character = nullptr;
    FBBBCharacterRuntimeData *RuntimeData = nullptr;
    USkeletalMeshComponent *CharacterMesh = nullptr;
    const FBBBCharacterAnimationConfig *AnimationConfig = nullptr;
    /** 生命阶段动作清理处理器 */
    FBBBCharacterLifeAnimationProcessor LifeProcessor;
    /** 起身选片与动作交接 */
    FBBBCharacterGetUpAnimationProcessor GetUpProcessor;
    FBBBCharacterAnimationLayerProcessor LayerProcessor;
    FBBBCharacterAnimationMontageProcessor MontageProcessor;
    FBBBCharacterAnimationActionProcessor ActionProcessor;
    FBBBCharacterAnimationFactProcessor FactProcessor;
    FBBBCharacterMuzzleProcessor MuzzleProcessor;
    FBBBCharacterRecoilProcessor RecoilProcessor;
    FBBBCharacterWeaponHandlingProcessor WeaponHandlingProcessor;
};
