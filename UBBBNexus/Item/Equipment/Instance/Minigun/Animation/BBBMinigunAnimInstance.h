#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimInstance.h"
#include "BBBWork/UBBBNexus/Player/Camera/Config/BBBPlayerCameraRecoilSettings.h"
#include "BBBMinigunAnimInstance.generated.h"

class UBBBMinigunDefinition;
class UAnimSequence;

/** 转管机枪动画图只读的动作结果 */
UCLASS(BlueprintType)
class ABBB_EVAC_API UBBBMinigunAnimInstance final : public UBBBEquipmentAnimInstance
{
    GENERATED_BODY()

public:
    /** @return 本武器专属的角色后坐力序列快照 */
    UAnimSequence *GetRecoilAnimation() const override
    {
        return RecoilAnimation;
    }

    /** @return 本次武器快照的世界时间 */
    float GetSnapshotTimeSeconds() const override
    {
        return SnapshotTimeSeconds;
    }

    /** @return 当前武器已经成立的开火序号 */
    int32 GetFireSequence() const override
    {
        return FireSequence;
    }

    /** @return 腰射相机后坐力配置快照 */
    FBBBPlayerCameraRecoilSettings GetHipFireCameraSettings() const override
    {
        return HipFireCameraSettings;
    }

    /** @return 瞄准相机后坐力配置快照 */
    FBBBPlayerCameraRecoilSettings GetAimFireCameraSettings() const override
    {
        return AimFireCameraSettings;
    }

    /** @return 空中相机冲量倍率快照 */
    float GetAirborneCameraImpulseScale() const override
    {
        return AirborneCameraImpulseScale;
    }

    /** @return 空中相机回零速度倍率快照 */
    float GetAirborneCameraRecoveryScale() const override
    {
        return AirborneCameraRecoveryScale;
    }

    /** @return 转管机枪是否正在换弹 */
    bool IsReloading() const override
    {
        return bIsReloading;
    }

    /** @return 最近一次开火至当前快照的间隔 */
    float GetTimeSinceLastFireSeconds() const override
    {
        return TimeSinceLastFireSeconds;
    }

    /** @return 腰射瞄准跟随速度快照 */
    float GetHipFireAimFollowSpeed() const override
    {
        return HipFireAimFollowSpeed;
    }

    /** @return 瞄准射击跟随速度快照 */
    float GetAimFireAimFollowSpeed() const override
    {
        return AimFireAimFollowSpeed;
    }

    /** @return 腰射后向后坐力权重快照 */
    float GetHipFireBackwardRecoilAlpha() const override
    {
        return HipFireBackwardRecoilAlpha;
    }

    /** @return 瞄准射击后向后坐力权重快照 */
    float GetAimFireBackwardRecoilAlpha() const override
    {
        return AimFireBackwardRecoilAlpha;
    }

    /** @return 腰射摇摆幅度快照 */
    FVector2D GetHipFireSwayAmplitudeDegrees() const override
    {
        return HipFireSwayAmplitudeDegrees;
    }

    /** @return 瞄准摇摆幅度快照 */
    FVector2D GetAimFireSwayAmplitudeDegrees() const override
    {
        return AimFireSwayAmplitudeDegrees;
    }

    /** @return 腰射摇摆频率快照 */
    FVector2D GetHipFireSwayFrequency() const override
    {
        return HipFireSwayFrequency;
    }

    /** @return 瞄准摇摆频率快照 */
    FVector2D GetAimFireSwayFrequency() const override
    {
        return AimFireSwayFrequency;
    }

    /** @return 空中瞄准跟随倍率快照 */
    float GetAirborneAimFollowScale() const override
    {
        return AirborneAimFollowScale;
    }

    /** @return 空中后向后坐力倍率快照 */
    float GetAirborneBackwardRecoilScale() const override
    {
        return AirborneBackwardRecoilScale;
    }

    /** @return 空中摇摆幅度倍率快照 */
    float GetAirborneSwayAmplitudeScale() const override
    {
        return AirborneSwayAmplitudeScale;
    }

    /** @return 空中摇摆频率倍率快照 */
    float GetAirborneSwayFrequencyScale() const override
    {
        return AirborneSwayFrequencyScale;
    }

    /** @return 下蹲目标跟随倍率的只读快照 */
    float GetCrouchedAimFollowScale() const override
    {
        return CrouchedAimFollowScale;
    }

    /** @return 下蹲后向震动倍率的只读快照 */
    float GetCrouchedBackwardRecoilScale() const override
    {
        return CrouchedBackwardRecoilScale;
    }

    /** @return 下蹲摇摆幅度倍率的只读快照 */
    float GetCrouchedSwayAmplitudeScale() const override
    {
        return CrouchedSwayAmplitudeScale;
    }

    /** @return 下蹲摇摆频率倍率的只读快照 */
    float GetCrouchedSwayFrequencyScale() const override
    {
        return CrouchedSwayFrequencyScale;
    }

    /** @return 下蹲镜头冲击倍率的只读快照 */
    float GetCrouchedCameraImpulseScale() const override
    {
        return CrouchedCameraImpulseScale;
    }

    /** @return 下蹲镜头回零速度倍率的只读快照 */
    float GetCrouchedCameraRecoveryScale() const override
    {
        return CrouchedCameraRecoveryScale;
    }

    /** @return 速度后坐静止轨迹幅度倍率的只读快照 */
    float GetSpeedRecoilScale() const override
    {
        return SpeedRecoilScale;
    }

    /** @return 速度后坐静止后向震动倍率的只读快照 */
    float GetSpeedBackwardRecoilScale() const override
    {
        return SpeedBackwardRecoilScale;
    }

    /** @return 速度后坐静止镜头冲击倍率的只读快照 */
    float GetSpeedCameraImpulseScale() const override
    {
        return SpeedCameraImpulseScale;
    }

    /** @return 速度后坐参考速度的只读快照 */
    float GetSpeedRecoilReferenceSpeed() const override
    {
        return SpeedRecoilReferenceSpeed;
    }

protected:
    /** 电机驱动事实 动画图自行平滑旋转 不作为玩法裁决 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (DisplayName = "电机正在驱动"))
    bool bIsSpinning = false;

    /** 预旋转配置快照 单位秒 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (DisplayName = "预旋转时间 秒"))
    float SpinUpSeconds = 0.18f;

    /** 停转配置快照 单位秒 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (DisplayName = "停转时间 秒"))
    float SpinDownSeconds = 0.25f;

    /** 全速枪管角速度快照 单位度每秒 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (DisplayName = "枪管旋转速度 度每秒"))
    float BarrelRotationSpeedDegrees = 2400.0f;

    /** 当前弹量 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (DisplayName = "已装填弹药"))
    int32 LoadedAmmo = 0;

    /** 当前弹匣容量 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (DisplayName = "弹药容量"))
    int32 AmmoCapacity = 0;

    /** 当前换弹状态 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (DisplayName = "正在换弹"))
    bool bIsReloading = false;

    /** 当前快照距离最近开火的时间 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (DisplayName = "距上次开火时间 秒"))
    float TimeSinceLastFireSeconds = 0.0f;

private:
    friend class FBBBMinigunAnimationProcessor;

    /** 由动画系统发布的专属后坐力序列引用 */
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> RecoilAnimation = nullptr;

    /**
     * 发布由动画系统整理的转管机枪事实
     * @param InLoadedAmmo			当前弹量
     * @param InAmmoCapacity			弹匣容量
     * @param bInReloading			当前换弹状态
     * @param InTimeSinceLastFireSeconds	距最近开火的时间
     * @return 无
     */
    void PublishMinigunSnapshot(
        int32 InLoadedAmmo,
        int32 InAmmoCapacity,
        bool bInReloading,
        bool bInSpinning,
        float InTimeSinceLastFireSeconds,
        int32 InFireSequence,
        float InSnapshotTimeSeconds,
        const UBBBMinigunDefinition &Definition);


    /** 腰射目标跟随速度 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "腰射瞄准跟随速度"))
    float HipFireAimFollowSpeed = 18.0f;

    /** 瞄准目标跟随速度 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "瞄准射击跟随速度"))
    float AimFireAimFollowSpeed = 18.0f;

    /** 腰射向后震动强度 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "腰射后向后坐力权重"))
    float HipFireBackwardRecoilAlpha = 0.0f;

    /** 瞄准向后震动强度 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "瞄准射击后向后坐力权重"))
    float AimFireBackwardRecoilAlpha = 0.0f;

    /** 腰射摇摆幅度 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "腰射摇摆幅度 角度"))
    FVector2D HipFireSwayAmplitudeDegrees = FVector2D::ZeroVector;

    /** 瞄准摇摆幅度 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "瞄准射击摇摆幅度 角度"))
    FVector2D AimFireSwayAmplitudeDegrees = FVector2D::ZeroVector;

    /** 腰射摇摆频率 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "腰射摇摆频率"))
    FVector2D HipFireSwayFrequency = FVector2D::ZeroVector;

    /** 瞄准摇摆频率 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "瞄准射击摇摆频率"))
    FVector2D AimFireSwayFrequency = FVector2D::ZeroVector;

    /** 空中跟随倍率 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "空中瞄准跟随倍率"))
    float AirborneAimFollowScale = 1.0f;

    /** 空中向后震动倍率 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "空中后向后坐力倍率"))
    float AirborneBackwardRecoilScale = 1.0f;

    /** 空中摇摆幅度倍率 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "空中摇摆幅度倍率"))
    float AirborneSwayAmplitudeScale = 1.0f;

    /** 空中摇摆频率倍率 */
    UPROPERTY(BlueprintReadOnly, Transient, meta = (AllowPrivateAccess = "true", DisplayName = "空中摇摆频率倍率"))
    float AirborneSwayFrequencyScale = 1.0f;

    /** 世界时间基本事实 供动画图计算持枪摇摆相位 */
    float SnapshotTimeSeconds = 0.0f;

    /** 开火事实序号 */
    UPROPERTY(Transient)
    int32 FireSequence = 0;

    /** 腰射镜头配置的只读副本 */
    UPROPERTY(Transient)
    FBBBPlayerCameraRecoilSettings HipFireCameraSettings;

    /** 瞄准镜头配置的只读副本 */
    UPROPERTY(Transient)
    FBBBPlayerCameraRecoilSettings AimFireCameraSettings;

    /** 空中镜头冲量倍率 */
    float AirborneCameraImpulseScale = 1.0f;

    /** 空中镜头回零倍率 */
    float AirborneCameraRecoveryScale = 1.0f;

    /** 下蹲目标跟随倍率 由动画系统发布 */
    float CrouchedAimFollowScale = 1.0f;

    /** 下蹲后向震动倍率 由动画系统发布 */
    float CrouchedBackwardRecoilScale = 1.0f;

    /** 下蹲摇摆幅度倍率 由动画系统发布 */
    float CrouchedSwayAmplitudeScale = 1.0f;

    /** 下蹲摇摆频率倍率 由动画系统发布 */
    float CrouchedSwayFrequencyScale = 1.0f;

    /** 下蹲镜头冲击倍率 由动画系统发布 */
    float CrouchedCameraImpulseScale = 1.0f;

    /** 下蹲镜头回零速度倍率 由动画系统发布 */
    float CrouchedCameraRecoveryScale = 1.0f;

    /** 速度后坐静止轨迹幅度倍率 由动画系统发布 */
    float SpeedRecoilScale = 1.0f;

    /** 速度后坐静止后向震动倍率 由动画系统发布 */
    float SpeedBackwardRecoilScale = 1.0f;

    /** 速度后坐静止镜头冲击倍率 由动画系统发布 */
    float SpeedCameraImpulseScale = 1.0f;

    /** 速度后坐参考速度 由动画系统发布 */
    float SpeedRecoilReferenceSpeed = 350.0f;
};
