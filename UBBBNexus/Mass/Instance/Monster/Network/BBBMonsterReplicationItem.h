#pragma once

#include "Engine/NetSerialization.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehavior.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterDamageTotals.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterTraversalFact.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterSpecialFact.h"
#include "BBBMonsterReplicationItem.generated.h"

class UBBBMonsterDefinition;

/** 单个小怪的当前复制结果 */
USTRUCT()
struct FBBBMonsterReplicationItem final
{
    GENERATED_BODY()

    UPROPERTY()
    FGuid InstanceId;

    /** 房主分配的活跃短编号 仅出生包携带完整 FGuid 后续运动/伤害/遗忘仅传 2 字节 */
    UPROPERTY()
    uint16 NetId = 0;

    /** 当前上台动作 无活动动作时压缩为空状态 */
    UPROPERTY()
    FBBBMonsterTraversalFact Traversal;

    /** 当前技能阶段 不传输冷却或命中历史 */
    UPROPERTY()
    FBBBMonsterSpecialFact Special;

    /** 同一代小怪只确定一次的出生种子 */
    UPROPERTY()
    uint32 BirthSeed = 0;

    UPROPERTY()
    uint32 Revision = 0;

    /** 五处当前永久伤口的资源身份 不复制残肢物理或伤害历史 */
    UPROPERTY()
    uint8 DismembermentPresets[5] = {};

    UPROPERTY()
    TObjectPtr<UBBBMonsterDefinition> Definition;

    UPROPERTY()
    FVector_NetQuantize10 Location = FVector::ZeroVector;

    UPROPERTY()
    FRotator Rotation = FRotator::ZeroRotator;

    UPROPERTY()
    FVector_NetQuantize10 Velocity = FVector::ZeroVector;

    UPROPERTY()
    EBBBMonsterBehavior Behavior = EBBBMonsterBehavior::Idle;

    UPROPERTY()
    uint32 ActionId = 0;

    UPROPERTY()
    float StateEnteredTime = 0.0f;

    /** 当前爬行转换的服务器时间 未爬行时为负 不复制命中过程 */
    UPROPERTY()
    float CrawlStartedAt = -1.0f;

    UPROPERTY()
    TArray<FBBBMonsterDamageTotals> Contributions;
};
