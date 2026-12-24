#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BBBLocomotionDatabaseSet.generated.h"

class UPoseSearchDatabase;

/**
 * 单个链接动画层持有的扁平运动匹配数据库映射表
 * 由主动画蓝图状态机按当前状态读取对应语义槽位，避免在各动画层重复维护选库逻辑
 */
UCLASS(BlueprintType)
class ABBB_EVAC_API UBBBLocomotionDatabaseSet final : public UDataAsset
{
    GENERATED_BODY()

public:
    /** 站立静止基础循环库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立静止", meta = (DisplayName = "站立待机"))
    TObjectPtr<UPoseSearchDatabase> StandIdles = nullptr;

    /** 站立原地转身库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立静止", meta = (DisplayName = "站立原地转身"))
    TObjectPtr<UPoseSearchDatabase> StandTurnInPlace = nullptr;

    /** 站立瞄准/开火小幅度原地转身库（可选，未配置时回退站立原地转身） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立静止", meta = (DisplayName = "站立瞄准/开火原地转身"))
    TObjectPtr<UPoseSearchDatabase> StandTurnInPlaceAim = nullptr;

    /** 站立步行制动停步库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立静止", meta = (DisplayName = "步行停步"))
    TObjectPtr<UPoseSearchDatabase> StandWalkStops = nullptr;

    /** 站立跑步制动停步库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立静止", meta = (DisplayName = "跑步停步"))
    TObjectPtr<UPoseSearchDatabase> StandRunStops = nullptr;

    /** 站立冲刺制动停步库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立静止", meta = (DisplayName = "冲刺停步"))
    TObjectPtr<UPoseSearchDatabase> StandSprintStops = nullptr;

    /** 站立静止轻落地库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立静止", meta = (DisplayName = "静止轻落地"))
    TObjectPtr<UPoseSearchDatabase> StandIdleLandsLight = nullptr;

    /** 站立静止重落地库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立静止", meta = (DisplayName = "静止重落地"))
    TObjectPtr<UPoseSearchDatabase> StandIdleLandsHeavy = nullptr;

    /** 站立步行循环库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立步行", meta = (DisplayName = "步行循环"))
    TObjectPtr<UPoseSearchDatabase> StandWalkLoops = nullptr;

    /** 站立步行起步库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立步行", meta = (DisplayName = "步行起步"))
    TObjectPtr<UPoseSearchDatabase> StandWalkStarts = nullptr;

    /** 站立步行急转库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立步行", meta = (DisplayName = "步行急转"))
    TObjectPtr<UPoseSearchDatabase> StandWalkPivots = nullptr;

    /** 站立步行大角度转体库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立步行", meta = (DisplayName = "步行转体过渡"))
    TObjectPtr<UPoseSearchDatabase> StandWalkSpinTransition = nullptr;

    /** 站立步行轻落地库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立步行", meta = (DisplayName = "步行轻落地"))
    TObjectPtr<UPoseSearchDatabase> StandWalkLandsLight = nullptr;

    /** 站立步行重落地库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立步行", meta = (DisplayName = "步行重落地"))
    TObjectPtr<UPoseSearchDatabase> StandWalkLandsHeavy = nullptr;

    /** 站立跑步循环库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立跑步", meta = (DisplayName = "跑步循环"))
    TObjectPtr<UPoseSearchDatabase> StandRunLoops = nullptr;

    /** 站立跑步起步库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立跑步", meta = (DisplayName = "跑步起步"))
    TObjectPtr<UPoseSearchDatabase> StandRunStarts = nullptr;

    /** 站立跑步急转库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立跑步", meta = (DisplayName = "跑步急转"))
    TObjectPtr<UPoseSearchDatabase> StandRunPivots = nullptr;

    /** 站立跑步大角度转体库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立跑步", meta = (DisplayName = "跑步转体过渡"))
    TObjectPtr<UPoseSearchDatabase> StandRunSpinTransition = nullptr;

    /** 站立跑步轻落地库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立跑步", meta = (DisplayName = "跑步轻落地"))
    TObjectPtr<UPoseSearchDatabase> StandRunLandsLight = nullptr;

    /** 站立跑步重落地库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立跑步", meta = (DisplayName = "跑步重落地"))
    TObjectPtr<UPoseSearchDatabase> StandRunLandsHeavy = nullptr;

    /** 站立冲刺循环库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立冲刺", meta = (DisplayName = "冲刺循环"))
    TObjectPtr<UPoseSearchDatabase> StandSprintLoops = nullptr;

    /** 站立冲刺起步库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立冲刺", meta = (DisplayName = "冲刺起步"))
    TObjectPtr<UPoseSearchDatabase> StandSprintStarts = nullptr;

    /** 站立冲刺急转库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立冲刺", meta = (DisplayName = "冲刺急转"))
    TObjectPtr<UPoseSearchDatabase> StandSprintPivots = nullptr;

    /** 站立冲刺轻落地库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立冲刺", meta = (DisplayName = "冲刺轻落地"))
    TObjectPtr<UPoseSearchDatabase> StandSprintLandsLight = nullptr;

    /** 站立冲刺重落地库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "站立冲刺", meta = (DisplayName = "冲刺重落地"))
    TObjectPtr<UPoseSearchDatabase> StandSprintLandsHeavy = nullptr;

    /** 蹲伏静止循环库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "蹲伏", meta = (DisplayName = "蹲伏待机"))
    TObjectPtr<UPoseSearchDatabase> CrouchIdles = nullptr;

    /** 蹲伏原地转身库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "蹲伏", meta = (DisplayName = "蹲伏原地转身"))
    TObjectPtr<UPoseSearchDatabase> CrouchTurnInPlace = nullptr;

    /** 蹲伏步行循环库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "蹲伏", meta = (DisplayName = "蹲走循环"))
    TObjectPtr<UPoseSearchDatabase> CrouchWalkLoops = nullptr;

    /** 蹲伏步行起步库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "蹲伏", meta = (DisplayName = "蹲走起步"))
    TObjectPtr<UPoseSearchDatabase> CrouchWalkStarts = nullptr;

    /** 蹲伏步行急转库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "蹲伏", meta = (DisplayName = "蹲走急转"))
    TObjectPtr<UPoseSearchDatabase> CrouchWalkPivots = nullptr;

    /** 蹲伏步行停步库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "蹲伏", meta = (DisplayName = "蹲走停步"))
    TObjectPtr<UPoseSearchDatabase> CrouchWalkStops = nullptr;

    /** 常规跳跃与空中循环库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "空中跳跃"))
    TObjectPtr<UPoseSearchDatabase> Jumps = nullptr;

    /** 高落差远距下落库 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "空中", meta = (DisplayName = "高空下落"))
    TObjectPtr<UPoseSearchDatabase> JumpsFar = nullptr;

    /**
     * 按状态机当前状态名称与本帧运动条件，收集本次运动匹配允许搜索的数据库列表
     */
    void CollectDatabasesForState(
        FName StateName,
        float Speed2D,
        bool bAiming,
        bool bIsStarting,
        bool bIsPivoting,
        bool bShouldTurnInPlace,
        bool bShouldSpinTransition,
        bool bJustLandedLight,
        bool bJustLandedHeavy,
        float TimeToLand,
        TArray<UPoseSearchDatabase *> &OutDatabases) const;
};
