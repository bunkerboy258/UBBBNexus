#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BBBWork/UBBBNexus/Player/Input/BBBPlayerInputConfig.h"
#include "BBBPlayerInputSystem.generated.h"
struct FInputActionValue;
class APlayerController;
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
    /** 解绑角色或关闭输入时通知角色停止持续动作 */
    void ReleaseHeldInputs();
    /** 清空本地采样和未提交的按键事件 */
    void ResetInput();
    /** 创建当前受控角色的相机 */
    void CreatePlayerCamera(APlayerController &Controller, ABBBCharacter &Target);
    /** 归还视角并释放旧相机 */
    void DestroyPlayerCamera(APlayerController *Controller);

    /** 保存最近一次移动轴采样 */
    void OnMove(const FInputActionValue &Value);
    /** 移动结束或取消时清空轴值 */
    void StopMoving();
    /** 累加本帧视角增量 */
    void OnLook(const FInputActionValue &Value);
    /** @return 是否允许开始主行为或精确瞄准 */
    bool CanStartInteraction() const;
    /** 记录持续状态和独立按下次数 */
    void OnFire(bool bHeld);
    /** 记录精确瞄准状态 */
    void OnAim(bool bHeld);
    /** 跳跃留到本帧提交 以便切换角色或关闭输入时清除 */
    void QueueJump();

    /** 请求选择快捷槽位 */
    void SubmitItemSlot(int32 Slot);
    /** 提交次要交互 */
    void SubmitReload();
    /** 提交救援开始或取消 */
    void SubmitRescue(bool bHeld);
    /** 提交蹲伏状态 */
    void SubmitCrouch(bool bCrouch);

    /** 更新视角并返回本帧控制朝向 */
    FRotator UpdateView(APlayerController &Controller);
    /** 将移动轴转换为世界方向 */
    void SubmitMovement(const FRotator &Facing);
    /** 提交奔跑状态 */
    void SubmitRun(bool bRun);
    /** 根据本帧视线提交瞄准目标 */
    void SubmitAim(APlayerController &Controller, const FVector &ViewDirection);
    /** 提交主行为与跳跃并清空本帧事件 */
    void SubmitActions();

    TWeakObjectPtr<ABBBCharacter> Character;
    UPROPERTY()
    TObjectPtr<ABBBPlayerCameraSystem> Camera;

    bool bInputEnabled = true;
    FVector2D MoveAxis = FVector2D::ZeroVector;
    FVector2D LookAxis = FVector2D::ZeroVector;
    bool bAim = false;
    bool bFire = false;
    /** 尚未交给角色的主行为按下次数 */
    int32 FirePressCount = 0;
    bool bJump = false;
};
