#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BBBWork/UBBBNexus/Player/Input/BBBPlayerInputConfig.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Aim/FBBBCharacterAimLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Locomotion/FBBBCharacterMovementLocalControlPacket.h"
#include "BBBPlayerInputSystem.generated.h"
class ABBBCharacter;
class ABBBPlayerCameraSystem;
class UEnhancedInputComponent;

/** 玩家输入适配层只向角色提交约定的数据包 */
UCLASS(ClassGroup = "BBB")
class ABBB_EVAC_API UBBBPlayerInputSystem final : public UActorComponent
{
    GENERATED_BODY()

public:
    UBBBPlayerInputSystem();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    /**
     * 绑定增强输入
     * @param Input	控制器输入组件
     * @return 无
     */
    void Bind(UEnhancedInputComponent &Input);
    /**
     * 切换输入目标并解除旧目标持续状态
     * @param Target	新角色或空
     * @return 无
     */
    void SetCharacter(ABBBCharacter *Target);
    /**
     * 设置外部输入屏蔽
     * @param bEnabled	是否允许玩家输入
     * @return 无
     */
    void SetInputEnabled(bool bEnabled);

    /**
     * 选择准星射线最近的场景或实体接触点 仅用于角色的实体瞄准姿态
     * @param ViewLocation	摄像机世界位置
     * @param ViewDirection	准星世界方向
     * @return 当前瞄准点 未命中时返回射线终点
     */
    FVector ResolveAimTargetWorld(const FVector& ViewLocation, const FVector& ViewDirection) const;

    /** @return 玩家玩法输入是否启用 */
    bool IsInputEnabled() const
    {
        return bInputEnabled;
    }

    UPROPERTY(EditDefaultsOnly, Category = "BBB|输入", meta = (DisplayName = "配置"))
    FBBBPlayerInputConfig Config;
    /** 本地玩家使用的相机蓝图类 */
    UPROPERTY(EditDefaultsOnly, Category = "BBB|相机", meta = (DisplayName = "相机类"))
    TSubclassOf<ABBBPlayerCameraSystem> CameraClass;
    /** 视角输入每单位对应的旋转角度 */
    UPROPERTY(EditDefaultsOnly, Category = "BBB|输入", meta = (ClampMin = "0.0", DisplayName = "基础转向速率"))
    float BaseTurnRate = 1.0f;
    UPROPERTY(EditDefaultsOnly, Category = "BBB|瞄准", meta = (DisplayName = "瞄准目标距离", ClampMin = "1.0", ClampMax = "10000.0", Units = "cm"))
    float AimTargetDistance = 10000.0f;

private:
    /** @param Slot\t前序快捷槽位索引 @return 无 */
    void SubmitItemSlot(int32 Slot);
    void SubmitReload();
    /** @param bRun 是否请求跑步 @return 无 */
    void SubmitRun(bool bRun);
    /** @param bCrouch 是否请求蹲伏 @return 无 */
    void SubmitCrouch(bool bCrouch);
    /** 提供奔跑动作当前值的增强输入组件 */
    TWeakObjectPtr<UEnhancedInputComponent> RunInputComponent;
    TWeakObjectPtr<ABBBCharacter> Character;
    UPROPERTY()
    TObjectPtr<ABBBPlayerCameraSystem> Camera;
    FBBBCharacterMovementLocalControlPacket MovementState;
    FBBBCharacterAimLocalControlPacket AimState;
    FVector2D MoveAxis = FVector2D::ZeroVector;
    FVector2D LookAxis = FVector2D::ZeroVector;
    bool bInputEnabled = true;
    bool bFire = false;
    /** 尚未交给角色的主行为按下次数 */
    int32 FirePressCount = 0;
    bool bJump = false;
};
