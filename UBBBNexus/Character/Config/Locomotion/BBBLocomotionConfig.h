#pragma once

#include "CoreMinimal.h"
#include "BBBLocomotionConfig.generated.h"

/** 角色输入 速度 加速 制动和碰撞配置 */
USTRUCT(BlueprintType)
struct FBBBCharacterLocomotionConfig
{
    GENERATED_BODY()

    /** 摇杆输入进入跑步档位的强度阈值 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|步态", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "模拟输入奔跑阈值"))
    float AnalogRunThreshold = 0.7f;

    /** 地面移动基础最大加速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|加速度", meta = (ClampMin = "0.0", DisplayName = "最大加速度"))
    float MaxAcceleration = 2100.0f;

    /** 无移动输入松手刹停时的地面制动减速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|制动", meta = (ClampMin = "0.0", DisplayName = "制动减速度"))
    float BrakingDeceleration = 1550.0f;

    /** 保持移动输入转向/变向时的地面制动减速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|制动", meta = (ClampMin = "0.0", DisplayName = "输入中制动减速度"))
    float BrakingDecelerationWithInput = 850.0f;

    /** 地面移动基础摩擦 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|摩擦力", meta = (ClampMin = "0.0", DisplayName = "地面摩擦力"))
    float GroundFriction = 4.5f;

    /** 无加速度刹停时使用的独立制动摩擦 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|摩擦力", meta = (ClampMin = "0.0", DisplayName = "制动摩擦力"))
    float BrakingFriction = 2.0f;

    /** 制动摩擦倍率 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|摩擦力", meta = (ClampMin = "0.0", DisplayName = "制动摩擦系数"))
    float BrakingFrictionFactor = 1.0f;

    /** 空中转向角速度（对齐 GASP 空中 200 度/秒；地面使用 -1 由 OffsetRootBone 平滑表现） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|空中", meta = (ClampMin = "0.0", DisplayName = "空中转向速度"))
    float AirRotationRateYaw = 200.0f;

    /** 垂直起跳速度（对齐跳跃动画起跳初速与约 0.72s 滞空节奏） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|空中", meta = (ClampMin = "0.0", DisplayName = "跳跃垂直速度"))
    float JumpZVelocity = 480.0f;

    /** 空中控制能力 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|空中", meta = (ClampMin = "0.0", DisplayName = "空中控制系数"))
    float AirControl = 0.35f;

    /** 重力缩放（与 JumpZVelocity 匹配峰值高度约 87cm） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|空中", meta = (ClampMin = "0.0", DisplayName = "重力倍率"))
    float GravityScale = 1.35f;

    /** 最小模拟摇杆移动速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|角色移动组件", meta = (ClampMin = "0.0", DisplayName = "最小模拟输入行走速度"))
    float MinAnalogWalkSpeed = 30.0f;

    /** 最大跨越台阶高度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|角色移动组件", meta = (ClampMin = "0.0", DisplayName = "最大台阶高度"))
    float MaxStepHeight = 45.0f;

    /** 最大可行走地面坡度角 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|角色移动组件", meta = (ClampMin = "0.0", ClampMax = "90.0", DisplayName = "可行走坡面角度"))
    float WalkableFloorAngle = 50.0f;

    /** 制动子步最大时间 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|角色移动组件", meta = (ClampMin = "0.0166", ClampMax = "0.05", DisplayName = "制动子步长"))
    float BrakingSubStepTime = 0.016f;

    /** 站立胶囊半径 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|碰撞", meta = (ClampMin = "0.0", DisplayName = "胶囊体半径"))
    float CapsuleRadius = 30.0f;

    /** 站立胶囊半高 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|碰撞", meta = (ClampMin = "0.0", DisplayName = "胶囊体半高"))
    float CapsuleHalfHeight = 86.0f;

    /** 蹲伏胶囊半高 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|碰撞", meta = (ClampMin = "0.0", DisplayName = "蹲伏胶囊体半高"))
    float CrouchedHalfHeight = 60.0f;

    /** 跪姿独立碰撞胶囊半径 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|倒地", meta = (DisplayName = "倒地胶囊半径", ClampMin = "1"))
    float DownedCapsuleRadius = 32.0f;

    /** 跪姿独立碰撞胶囊半高 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|倒地", meta = (DisplayName = "倒地胶囊半高", ClampMin = "1"))
    float DownedCapsuleHalfHeight = 40.0f;
};
