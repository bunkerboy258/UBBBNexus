#pragma once

#include "CoreMinimal.h"
#include "Mass/EntityHandle.h"
#include "NavigationData.h"
#include "UObject/Object.h"

#include "BBBMonsterNavigationRequest.generated.h"

class ARecastNavMesh;
class UBBBMonsterDefinition;

/** 一次原生异步查询的不可变参数与回执 由导航处理器对象池复用 避免每帧 NewObject 与 GC 压力 */
UCLASS(Transient)
class UBBBMonsterNavigationRequest final : public UObject
{
    GENERATED_BODY()

public:
    /** 发起查询的完整实体身份 */
    FMassEntityHandle Entity;
    /** 查询时的行为身份 */
    uint32 ActionId = 0;
    /** 查询时的目标版本 */
    uint32 TargetRevision = 0;
    /** 原生请求编号 */
    uint32 QueryId = 0;
    /** 对象池复用代际令牌 防止迟到回调污染已复用的请求对象 */
    uint64 RequestToken = 0;
    /** 当前请求独占的跨障能力 提交后不再修改 供爬障链接回调校验 */
    float TraversalLimit = 0;
    /** 查询对应的爬行姿态 */
    bool bCrawling = false;
    /** 查询是否允许追击用部分路径 */
    bool bChase = false;
    /** 发起时的导航起点 */
    FVector Start = FVector::ZeroVector;
    /** 投影后的目标点 */
    FVector End = FVector::ZeroVector;
    /** 投影前的目标点 */
    FVector Goal = FVector::ZeroVector;
    /** 发起时的业务目标位置 */
    FVector RequestedGoal = FVector::ZeroVector;
    /** 当前请求使用的导航数据 */
    TWeakObjectPtr<ARecastNavMesh> NavData;
    /** 当前请求使用的规则 */
    TWeakObjectPtr<const UBBBMonsterDefinition> Definition;
    /** 独立过滤器 保持到处理器消费结果 */
    FSharedConstNavQueryFilter Filter;
    /** 原生查询回执 */
    FNavPathSharedPtr ResultPath;
    /** 原生查询结果 */
    ENavigationQueryResult::Type Result = ENavigationQueryResult::Invalid;
    /** 开始排队的单调时间 */
    double StartedAt = 0;
    /** 收到回执的单调时间 */
    double CompletedAt = 0;
    /** 回调只写本请求的回执 */
    bool bComplete = false;

    /** 回收前重置引用并推进令牌 */
    void ResetForPool()
    {
        ++RequestToken;
        Entity = FMassEntityHandle();
        ActionId = 0;
        TargetRevision = 0;
        QueryId = INVALID_NAVQUERYID;
        TraversalLimit = 0.0f;
        bCrawling = false;
        bChase = false;
        Start = FVector::ZeroVector;
        End = FVector::ZeroVector;
        Goal = FVector::ZeroVector;
        RequestedGoal = FVector::ZeroVector;
        NavData.Reset();
        Definition.Reset();
        Filter.Reset();
        ResultPath.Reset();
        Result = ENavigationQueryResult::Invalid;
        StartedAt = 0.0;
        CompletedAt = 0.0;
        bComplete = false;
    }
};
