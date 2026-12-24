#pragma once
#include "BBBWork/UBBBNexus/Item/BBBItemType.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/LifeSystem/DomainData/Definitions/BBBCharacterLifePhase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Config/BBBEquipmentType.h"
#include "BBBCharacterAnimationFactState.generated.h"

class UAnimSequence;
class UBBBLocomotionDatabaseSet;

/** 游戏线程维护并提交给动画实例的角色动画事实状态 */
USTRUCT()
struct FBBBCharacterAnimationFactState final
{
    GENERATED_BODY()
    /** 已成立的动画层运动匹配库表引用 */
    UPROPERTY(Transient)
    TObjectPtr<const UBBBLocomotionDatabaseSet> LocomotionDatabaseSet = nullptr;

    /** 当前实际持有物品的静态类别 */
    EBBBItemType ItemType = EBBBItemType::Misc;

    /** 当前生命阶段 */
    UPROPERTY(Transient)
    EBBBCharacterLifePhase LifePhase = EBBBCharacterLifePhase::Alive;

    /** 实际持有装备的配置类别 空手时为无 */
    UPROPERTY(Transient)
    EBBBEquipmentType EquipmentType = EBBBEquipmentType::None;

    /** 当前装备提供的角色双手握姿 未配置或空手时为空 */
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> CharacterGripPose = nullptr;

    /** 当前装备的开火意图手指握姿 */
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> CharacterFireGripPose = nullptr;

    /** 已有开火输入的表现快照 与实际发射结果无关 */
    UPROPERTY(Transient)
    bool bFire = false;

    /** 当前实际装备的父骨骼空间右腕增量 空手时为零 */
    UPROPERTY(Transient)
    FRotator RightHandGripRotationOffset = FRotator::ZeroRotator;



    /** 上次动画采集时全身槽位是否仍在播放 */
    UPROPERTY(Transient)
    bool bFullBodyPlaying = false;

    /** 角色世界位置 */
    UPROPERTY(Transient)
    FVector ActorLocation = FVector::ZeroVector;

    /** 角色世界旋转 */
    UPROPERTY(Transient)
    FRotator ActorRotation = FRotator::ZeroRotator;

    /** 骨骼网格组件世界变换 */
    UPROPERTY(Transient)
    FTransform MeshWorldTransform = FTransform::Identity;

    /** 角色当前速度 */
    UPROPERTY(Transient)
    FVector Velocity = FVector::ZeroVector;

    /** 移动组件上次更新速度 */
    UPROPERTY(Transient)
    FVector LastUpdateVelocity = FVector::ZeroVector;

    /** 脚底节点的基座补偿量 包含世界锚点的水平回移及坡面无法解释的高度增量 */
    FVector FootBaseTranslationDelta = FVector::ZeroVector;

    /** 上一采样帧的活动支撑组件 避免切换地面时串用变换 */
    TWeakObjectPtr<UPrimitiveComponent> LastMovingBase;

    /** 上一采样帧的活动支撑组件世界变换 */
    FTransform LastMovingBaseTransform = FTransform::Identity;

    /** 移动组件当前加速度 */
    UPROPERTY(Transient)
    FVector Acceleration = FVector::ZeroVector;

    /** 移动组件当前允许的最大加速度 */
    UPROPERTY(Transient)
    float MaxAcceleration = 0.0f;

    /** 已解析或还原的世界朝向事实 */
    UPROPERTY(Transient)
    FRotator FacingWorld = FRotator::ZeroRotator;

    /** 控制器当前观察旋转 */
    UPROPERTY(Transient)
    FRotator ControlRotation = FRotator::ZeroRotator;

    /** 已解析或还原的持续移动输入 不表示 CMC 的实际加速度 */
    UPROPERTY(Transient)
    FVector MovementInput = FVector::ZeroVector;

    /** 移动输入方向附近的第一处阻挡面世界法线 未命中时为零 */
    UPROPERTY(Transient)
    FVector BlockingSurfaceNormal = FVector::ZeroVector;

    /** 沿第一阻挡面移动时附近的第二处阻挡面世界法线 未命中时为零 */
    UPROPERTY(Transient)
    FVector SecondaryBlockingSurfaceNormal = FVector::ZeroVector;

    /** 角色当前是否跑步 */
    UPROPERTY(Transient)
    bool bIsRunning = false;

    /** 角色当前是否冲刺 */
    UPROPERTY(Transient)
    bool bIsSprinting = false;

    /** 角色当前是否滑铲 */
    UPROPERTY(Transient)
    bool bIsSliding = false;

    /** 玩家当前是否保持蹲伏输入 */
    bool bCrouchRequested = false;

    /** 玩家当前是否保持跑步输入 */
    bool bRunRequested = false;

    /** 移动组件当前移动模式 */
    UPROPERTY(Transient)
    TEnumAsByte<EMovementMode> MovementMode = MOVE_None;

    /** 地面摩擦力 */
    UPROPERTY(Transient)
    float GroundFriction = 0.0f;

    /** 制动摩擦力 */
    UPROPERTY(Transient)
    float BrakingFriction = 0.0f;

    /** 制动摩擦力倍率 */
    UPROPERTY(Transient)
    float BrakingFrictionFactor = 0.0f;

    /** 行走制动减速度 */
    UPROPERTY(Transient)
    float BrakingDecelerationWalking = 0.0f;

    /** 当前移动模式使用的速度上限 */
    UPROPERTY(Transient)
    float MaxSpeed = 0.0f;

    /** 移动组件制动积分使用的子步间隔 */
    UPROPERTY(Transient)
    float BrakingSubStepTime = 0.0f;

    /** 当前重力加速度 */
    UPROPERTY(Transient)
    float GravityZ = 0.0f;

    /** 角色到地面的距离 */
    UPROPERTY(Transient)
    float GroundDistance = -1.0f;

    /** 是否使用独立制动摩擦力 */
    UPROPERTY(Transient)
    bool bUseSeparateBrakingFriction = false;

    /** 是否正在地面移动 */
    UPROPERTY(Transient)
    bool bIsMovingOnGround = false;

    /** 是否正在蹲伏 */
    UPROPERTY(Transient)
    bool bIsCrouching = false;

    /** 当前是否处于自由移动朝向模式 (CMC bOrientRotationToMovement) */
    UPROPERTY(Transient)
    bool bOrientRotationToMovement = true;

    /** 已绑定武器动画实例 */
    bool bWeaponAnimationBound = false;
    /** 绑定武器的开火序号 */
    int32 WeaponFireSequence = 0;
    /** 绑定武器距最近一次开火的秒数 */
    float WeaponSecondsSinceFire = 0.0f;

    /** 当前是否具有瞄准意图 */
    UPROPERTY(Transient)
    bool bIsAiming = false;


    /** 角色组件空间中的瞄准目标 */
    UPROPERTY(Transient)
    FVector AimTargetComponentSpace = FVector::ZeroVector;

    /** 当前枪口在角色 hand_r 骨骼空间中的变换 获取失败时为单位变换 */
    UPROPERTY(Transient)
    FTransform MuzzleTransformHandRSpace = FTransform::Identity;

    /** 本帧是否成功采集有效枪口 获取失败时禁用瞄准求解 */
    UPROPERTY(Transient)
    bool bHasMuzzle = false;

};
