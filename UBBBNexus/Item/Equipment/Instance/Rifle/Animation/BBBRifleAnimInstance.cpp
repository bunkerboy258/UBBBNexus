#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Animation/BBBRifleAnimInstance.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"

void UBBBRifleAnimInstance::PublishRifleSnapshot(
    const int32 InLoadedAmmo,
    const int32 InAmmoCapacity,
    const bool bInReloading,
    const float InTimeSinceLastFireSeconds,
    const int32 InFireSequence,
    const float InSnapshotTimeSeconds,
    UAnimSequence *InRecoilPose,
    const UBBBRifleDefinition &Definition)
{
    // 游戏线程统一发布 动画图不再读取装备可变黑板
    check(IsInGameThread());
    // 先复制本帧的动作结果和采样时间.
    LoadedAmmo = InLoadedAmmo;
    AmmoCapacity = InAmmoCapacity;
    this->bIsReloading = bInReloading;
    TimeSinceLastFireSeconds = InTimeSinceLastFireSeconds;
    FireSequence = InFireSequence;
    SnapshotTimeSeconds = InSnapshotTimeSeconds;
    // 再从同一份定义读取动画资源与姿态参数.
    RecoilAnimation = InRecoilPose;
    HipFireAimFollowSpeed = Definition.HipFireSettings.AimFollowSpeed;
    AimFireAimFollowSpeed = Definition.AimFireSettings.AimFollowSpeed;
    HipFireBackwardRecoilAlpha = Definition.HipFireSettings.BackwardRecoilAlpha;
    AimFireBackwardRecoilAlpha = Definition.AimFireSettings.BackwardRecoilAlpha;
    HipFireSwayAmplitudeDegrees = Definition.HipFireSettings.SwayAmplitudeDegrees;
    AimFireSwayAmplitudeDegrees = Definition.AimFireSettings.SwayAmplitudeDegrees;
    HipFireSwayFrequency = Definition.HipFireSettings.SwayFrequency;
    AimFireSwayFrequency = Definition.AimFireSettings.SwayFrequency;
    AirborneAimFollowScale = Definition.AirborneModifiers.AimFollowScale;
    AirborneBackwardRecoilScale = Definition.AirborneModifiers.BackwardRecoilScale;
    AirborneSwayAmplitudeScale = Definition.AirborneModifiers.SwayAmplitudeScale;
    AirborneSwayFrequencyScale = Definition.AirborneModifiers.SwayFrequencyScale;
    // 镜头配置和姿态修正与本次动作快照一同发布.
    HipFireCameraSettings = Definition.HipFireCameraSettings;
    AimFireCameraSettings = Definition.AimFireCameraSettings;
    AirborneCameraImpulseScale = Definition.AirborneCameraImpulseScale;
    AirborneCameraRecoveryScale = Definition.AirborneCameraRecoveryScale;
    CrouchedAimFollowScale = Definition.CrouchedModifiers.AimFollowScale;
    CrouchedBackwardRecoilScale = Definition.CrouchedModifiers.BackwardRecoilScale;
    CrouchedSwayAmplitudeScale = Definition.CrouchedModifiers.SwayAmplitudeScale;
    CrouchedSwayFrequencyScale = Definition.CrouchedModifiers.SwayFrequencyScale;
    CrouchedCameraImpulseScale = Definition.CrouchedModifiers.CameraImpulseScale;
    CrouchedCameraRecoveryScale = Definition.CrouchedModifiers.CameraRecoveryScale;
    SpeedRecoilScale = Definition.SpeedRecoilModifiers.RecoilScale;
    SpeedBackwardRecoilScale = Definition.SpeedRecoilModifiers.BackwardRecoilScale;
    SpeedCameraImpulseScale = Definition.SpeedRecoilModifiers.CameraImpulseScale;
    SpeedRecoilReferenceSpeed = Definition.SpeedRecoilModifiers.ReferenceSpeed;
}
