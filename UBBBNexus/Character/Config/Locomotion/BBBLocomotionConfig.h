#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "BBBLocomotionConfig.generated.h"

/** 定义官方运动匹配角色的速度 加速 制动和碰撞配置 */
USTRUCT(BlueprintType)
struct FBBBCharacterLocomotionConfig
{
    GENERATED_BODY()

    FBBBCharacterLocomotionConfig()
    {
        StrafeDirectionSpeedCurve.EditorCurveData.SetKeys({
            FRichCurveKey(0.0f, 0.0f),
            FRichCurveKey(45.0f, 0.0f),
            FRichCurveKey(80.0f, 1.0f),
            FRichCurveKey(100.0f, 1.0f),
            FRichCurveKey(135.0f, 2.0f),
            FRichCurveKey(180.0f, 2.0f)
        });
    }

    /** 前进 侧移 后退方向的行走速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|步态", meta = (DisplayName = "行走速度"))
    FVector WalkSpeeds = FVector(190.0f, 170.0f, 155.0f);

    /** 前进 侧移 后退方向的奔跑速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|步态", meta = (DisplayName = "奔跑速度"))
    FVector RunSpeeds = FVector(510.0f, 400.0f, 340.0f);

    /** 前进 侧移 后退方向的冲刺速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|步态", meta = (DisplayName = "冲刺速度"))
    FVector SprintSpeeds = FVector(720.0f, 540.0f, 420.0f);

    /** 前进 侧移 后退方向的蹲伏速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|步态", meta = (DisplayName = "蹲伏速度"))
    FVector CrouchSpeeds = FVector(165.0f, 150.0f, 135.0f);

    /** 将移动方向绝对角映射为前进 侧移 后退插值区间的官方曲线 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|步态", meta = (DisplayName = "侧移速度映射曲线"))
    FRuntimeFloatCurve StrafeDirectionSpeedCurve;

    /** 摇杆输入进入跑步档位的强度阈值 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|步态", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "模拟输入奔跑阈值"))
    float AnalogRunThreshold = 0.7f;

    /** 允许跑步的最大输入方向偏角 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|步态", meta = (ClampMin = "0.0", ClampMax = "180.0", DisplayName = "奔跑方向限制"))
    float RunDirectionLimit = 50.0f;

    /** 地面移动基础最大加速度（步行与奔跑，以及冲刺低速端） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|加速度", meta = (ClampMin = "0.0", DisplayName = "最大加速度"))
    float MaxAcceleration = 2100.0f;

    /** 冲刺达到高速端时的最小加速度（对齐 GASP 300..700 -> 800..300 惯性弧线） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|加速度", meta = (ClampMin = "0.0", DisplayName = "冲刺高速最小加速度"))
    float SprintMinAcceleration = 1250.0f;

    /** 无移动输入松手刹停时的地面制动减速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|制动", meta = (ClampMin = "0.0", DisplayName = "制动减速度"))
    float BrakingDeceleration = 1550.0f;

    /** 保持移动输入转向/变向时的地面制动减速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|制动", meta = (ClampMin = "0.0", DisplayName = "输入中制动减速度"))
    float BrakingDecelerationWithInput = 850.0f;

    /** 地面移动基础摩擦（步行与奔跑，以及冲刺低速端） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|摩擦力", meta = (ClampMin = "0.0", DisplayName = "地面摩擦力"))
    float GroundFriction = 4.5f;

    /** 冲刺达到高速端时的最小地面摩擦（对齐 GASP 0..500 -> 5.0..3.0） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|摩擦力", meta = (ClampMin = "0.0", DisplayName = "冲刺高速最小摩擦力"))
    float SprintMinGroundFriction = 2.75f;

    /** 无加速度刹停时使用的独立制动摩擦 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|摩擦力", meta = (ClampMin = "0.0", DisplayName = "制动摩擦力"))
    float BrakingFriction = 2.0f;

    /** 制动摩擦倍率 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|摩擦力", meta = (ClampMin = "0.0", DisplayName = "制动摩擦系数"))
    float BrakingFrictionFactor = 1.0f;

    /** 空中转向角速度（对齐 GASP 空中 200 度/秒；地面使用 -1 由 OffsetRootBone 平滑表现） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|空中", meta = (ClampMin = "0.0", DisplayName = "空中转向速度"))
    float AirRotationRateYaw = 200.0f;

    /** 垂直起跳速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|空中", meta = (ClampMin = "0.0", DisplayName = "跳跃垂直速度"))
    float JumpZVelocity = 540.0f;

    /** 空中控制能力 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|空中", meta = (ClampMin = "0.0", DisplayName = "空中控制系数"))
    float AirControl = 0.35f;

    /** 重力缩放 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|空中", meta = (ClampMin = "0.0", DisplayName = "重力倍率"))
    float GravityScale = 1.25f;

    /** 最小模拟摇杆移动速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|角色移动组件", meta = (ClampMin = "0.0", DisplayName = "最小模拟输入行走速度"))
    float MinAnalogWalkSpeed = 150.0f;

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

    /** 进入滑铲所需的水平速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲进入速度"))
    float SlideEnterSpeed = 380.0f;

    /** 低于该水平速度时结束滑铲 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲退出速度"))
    float SlideExitSpeed = 200.0f;

    /** 进入后保持加速的时间 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲初始加速时间"))
    float SlideInitialBoostTime = 0.2f;

    /** 初始加速阶段允许达到的速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲初始加速速度"))
    float SlideInitialBoostSpeed = 800.0f;

    /** 初始加速阶段的加速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲初始加速度"))
    float SlideInitialBoostAcceleration = 2000.0f;

    /** 初始加速结束后沿滑行方向保留的加速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲后续加速度"))
    float SlideAfterBoostAcceleration = 300.0f;

    /** 下坡达到该坡度时使用陡坡速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", ClampMax = "90.0", DisplayName = "滑铲陡坡角度"))
    float SlideSteepSlopeAngle = 40.0f;

    /** 小于该坡度时视为平地 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", ClampMax = "90.0", DisplayName = "滑铲缓坡角度"))
    float SlideShallowSlopeAngle = 10.0f;

    /** 陡下坡允许的最高速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲陡坡速度"))
    float SlideSteepSlopeSpeed = 800.0f;

    /** 陡上坡允许的最高速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲缓坡速度"))
    float SlideShallowSlopeSpeed = 500.0f;

    /** 平地滑行允许的最高速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲平地速度"))
    float SlideFlatGroundSpeed = 100.0f;

    /** 陡上坡使用的制动减速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲陡坡减速度"))
    float SlideSteepSlopeDeceleration = 2000.0f;

    /** 平地与下坡使用的制动减速度 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲平地减速度"))
    float SlideFlatGroundDeceleration = 500.0f;

    /** 滑行中按输入方向追向的强度 1 约在一秒内对齐 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲转向强度"))
    float SlideTurningStrength = 1.0f;

    /** 滑行期间的地面摩擦 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BBB|移动|滑铲", meta = (ClampMin = "0.0", DisplayName = "滑铲地面摩擦"))
    float SlideGroundFriction = 0.0f;
};
