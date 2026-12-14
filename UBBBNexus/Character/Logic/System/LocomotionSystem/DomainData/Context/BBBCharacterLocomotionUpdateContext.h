#pragma once

class AActor;
class ACharacter;
class UCharacterMovementComponent;
class UCurveFloat;
struct FBBBCharacterControlState;
struct FBBBCharacterLocomotionConfig;
struct FBBBCharacterLocomotionState;

struct FBBBCharacterWorldState;
struct FBBBCharacterNetworkIdentityState;
struct FBBBCharacterAnimationFactState;
struct FBBBCharacterAnimationMontageState;
struct FBBBCharacterLifeState;
struct FBBBCharacterRuntimeData;

/** 本次角色移动更新使用的栈上上下文 */
struct FBBBCharacterLocomotionUpdateContext final
{
    /** 受控角色 */
    ACharacter &Character;

    /** 角色移动组件 */
    UCharacterMovementComponent &Movement;

    /** 角色移动状态 */
    FBBBCharacterLocomotionState &LocomotionState;

    /** 输入系统已经裁决的控制状态 */
    const FBBBCharacterControlState &ControlState;

    /** 角色移动配置 */
    const FBBBCharacterLocomotionConfig &Config;

    /** 横移方向速度曲线 */
    const UCurveFloat &StrafeSpeedMapCurve;
    /** 主管线已经裁决的执行模式 */
    const FBBBCharacterNetworkIdentityState &Execution;
    /** 上次动画更新发布的播放事实 */
    const FBBBCharacterAnimationFactState &AnimationFacts;
    /** 生命领域已经成立的阶段 */
    const FBBBCharacterLifeState &Life;
    /** 角色现在实际拿在主手里的物品 */
    const AActor *MainHandItem;
    /** 本帧朝向插值时间 */
    float DeltaSeconds;
    /** 移动处理器从这名角色的运行数据里更新状态 */
    FBBBCharacterRuntimeData &Data;
};
