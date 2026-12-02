
#pragma once
#include "CoreMinimal.h"
#include "BBBAimState.generated.h"

class ABBBEquipment;

USTRUCT(BlueprintType)
//角色运行时瞄准状态数据
struct FBBBAimState final
{
    GENERATED_BODY()

    //是否保持瞄准姿态
    UPROPERTY(BlueprintReadOnly, meta = (DisplayName = "正在瞄准"))
    bool bIsAiming = false;

    //理想瞄准目标点的世界坐标
    UPROPERTY(BlueprintReadOnly, meta = (DisplayName = "世界空间瞄准目标"))
    FVector AimTargetWorld = FVector::ZeroVector;

    /** 角色实际交给动画的世界空间瞄准点 */
    FVector PoseAimTargetWorld = FVector::ZeroVector;

    /** 缓存属于当前手持装备 */
    TWeakObjectPtr<ABBBEquipment> DepthEquipment;
    /** 最近接受的射线深度 单位厘米 */
    double AcceptedDepth = 0.0;
    /** 上次送入姿势的射线深度 单位厘米 */
    double PoseDepth = 0.0;
    /** 最近接受的点是否在枪口安全半径内 */
    bool bAcceptedNear = false;
    /** 等待确认的深度变化方向 零表示没有候选 */
    int32 PendingDirection = 0;
    /** 候选深度首次出现的游戏时间 */
    double PendingSince = 0.0;
    /** 过渡开始的游戏时间 负值表示直接跟随 */
    double BlendSince = -1.0;
    /** 过渡开始时输出的射线深度 */
    double BlendStartDepth = 0.0;

};
