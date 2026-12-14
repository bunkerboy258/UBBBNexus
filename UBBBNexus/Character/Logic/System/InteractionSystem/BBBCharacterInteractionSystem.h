#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterQuickMeleeContactProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterUseProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterUseReleaseProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterUseFinishProcessor.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterInteractionVisibilityProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterInteractionActionPermissionProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterInteractionSelectionProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterInteractionLifecycleProcessor.h"

#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/Processors/BBBCharacterInteractionInputProcessor.h"

class FBBBCharacterInitializer;
class FBBBCharacterUpdatePipeline;
class ABBBCharacter;
class ABBBEquipment;
class USkeletalMeshComponent;
struct FBBBCharacterInteractionConfig;
struct FBBBCharacterRuntimeData;

/** 管理角色实际拿在手上和正在使用的物品 背包中选的是哪一格由 ItemSystem 维护 */
class ABBB_EVAC_API FBBBCharacterInteractionSystem final
{
public:
private:
    friend class FBBBCharacterInitializer;
    friend class FBBBCharacterUpdatePipeline;
    friend class FBBBCharacterShutdown;

    /** @return 无 解除实际装备关系并清理镜像实例 */
    void Shutdown();

    /**
     * 根据本轮选择卸下旧物品 再挂接新的主手物品
     * @return 无
     */
    void Update();

    /** @return 无 处理使用和结束通知 更新显隐状态并把角色输入交给手持装备 */
    void UpdateUsage();

    /**
     * 记录角色和右手挂点 后续更新从同一个角色读取物品状态
     * @param InCharacterMesh		角色骨骼网格
     * @param InRuntimeData			角色各系统共用的运行数据
     * @param InCharacter			装备实例生命周期所有者
     * @param InInteractionConfig	角色持有物品交互配置
     * @return 无
     */
    void Initialize(
        USkeletalMeshComponent &InCharacterMesh,
        FBBBCharacterRuntimeData &InRuntimeData,
        ABBBCharacter &InCharacter,
        const FBBBCharacterInteractionConfig &InInteractionConfig);

    /** 角色装备黑板 */
    FBBBCharacterRuntimeData *RuntimeData = nullptr;

    /** 角色骨骼网格 */
    USkeletalMeshComponent *CharacterMesh = nullptr;

    /** 装备实例生命周期所有者 */
    ABBBCharacter *Character = nullptr;

    /** 右手装备挂接插槽 */
    FName RightHandSocketName = NAME_None;

    FBBBCharacterQuickMeleeContactProcessor QuickMeleeContactProcessor;
    FBBBCharacterUseProcessor ConsumableUseProcessor;
    FBBBCharacterUseReleaseProcessor ConsumableReleaseProcessor;
    FBBBCharacterUseFinishProcessor ConsumableFinishProcessor;
    /** 装备选择处理器 */
    FBBBCharacterInteractionSelectionProcessor SelectionProcessor;

    /** 装备生命周期处理器 */
    FBBBCharacterInteractionLifecycleProcessor LifecycleProcessor;

    /** 动画通知通信处理器 */
    FBBBCharacterInteractionInputProcessor AnimationInputProcessor;

    /** CMC 前的持有者操作许可通信 */
    FBBBCharacterInteractionActionPermissionProcessor ActionPermissionProcessor;
    /** 临时收起与恢复通信 */
    FBBBCharacterInteractionVisibilityProcessor VisibilityProcessor;

};
