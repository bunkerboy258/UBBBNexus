#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Curves/CurveFloat.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimationFacts.h"
#include "BBBWork/UBBBNexus/Player/Camera/Config/BBBPlayerCameraRecoilSettings.h"
#include "BBBEquipmentAnimInstance.generated.h"

class UAnimMontage;
class UAnimSequence;

/** 动画图从当前装备自己的动画实例读数据 两件同型号装备也各有一份 */
UCLASS(BlueprintType)
class ABBB_EVAC_API UBBBEquipmentAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    /**
     * 在装备动画实例上播放已经批准的蒙太奇
     * @param Montage 待播放的装备蒙太奇
     * @param Entry	接入时刻
     * @return 是否成功开始播放
     */
    bool PlayEquipmentMontage(UAnimMontage &Montage, float Entry = 0.0f);

    /** @return 本帧装备动画事实 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    FBBBEquipmentAnimationFacts GetAnimationFacts() const
    {
        return AnimationFacts;
    }

    /** @return 左手握持目标在角色 hand_r 骨骼空间中的位置 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    FVector GetLeftHandTargetHandRSpace() const
    {
        return AnimationFacts.LeftHandTargetHandRSpace;
    }

    /** @return 左手握持目标相对角色 hand_r 骨骼的旋转 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    FRotator GetLeftHandTargetHandRSpaceRotation() const
    {
        return AnimationFacts.LeftHandTargetHandRSpaceRotation;
    }

    /** @return 本帧左手握持目标是否有效 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    bool HasLeftHandTarget() const
    {
        return AnimationFacts.bHasLeftHandTarget;
    }

    /** @return 当前装备的角色后坐力序列 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual UAnimSequence *GetRecoilAnimation() const
    {
        return nullptr;
    }

    /** @return 当前装备动作快照的时间 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetSnapshotTimeSeconds() const
    {
        return 0.0f;
    }

    /** @return 当前装备成立的开火序号 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual int32 GetFireSequence() const
    {
        return 0;
    }

    /** @return 当前装备是否正在换弹 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual bool IsReloading() const
    {
        return false;
    }

    /** @return 当前快照距离最近开火的秒数 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetTimeSinceLastFireSeconds() const
    {
        return 0.0f;
    }

    /** @return 腰射瞄准跟随速度 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetHipFireAimFollowSpeed() const
    {
        return 18.0f;
    }

    /** @return 瞄准射击跟随速度 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetAimFireAimFollowSpeed() const
    {
        return 18.0f;
    }

    /** @return 腰射后向后坐力权重 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetHipFireBackwardRecoilAlpha() const
    {
        return 0.0f;
    }

    /** @return 瞄准射击后向后坐力权重 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetAimFireBackwardRecoilAlpha() const
    {
        return 0.0f;
    }

    /** @return 腰射摇摆幅度 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual FVector2D GetHipFireSwayAmplitudeDegrees() const
    {
        return FVector2D::ZeroVector;
    }

    /** @return 瞄准摇摆幅度 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual FVector2D GetAimFireSwayAmplitudeDegrees() const
    {
        return FVector2D::ZeroVector;
    }

    /** @return 腰射摇摆频率 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual FVector2D GetHipFireSwayFrequency() const
    {
        return FVector2D::ZeroVector;
    }

    /** @return 瞄准摇摆频率 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual FVector2D GetAimFireSwayFrequency() const
    {
        return FVector2D::ZeroVector;
    }

    /** @return 空中瞄准跟随倍率 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetAirborneAimFollowScale() const
    {
        return 1.0f;
    }

    /** @return 空中后向后坐力倍率 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetAirborneBackwardRecoilScale() const
    {
        return 1.0f;
    }

    /** @return 空中摇摆幅度倍率 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetAirborneSwayAmplitudeScale() const
    {
        return 1.0f;
    }

    /** @return 空中摇摆频率倍率 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetAirborneSwayFrequencyScale() const
    {
        return 1.0f;
    }

    /** @return 当前装备腰射镜头贡献 无贡献时冲量为零 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual FBBBPlayerCameraRecoilSettings GetHipFireCameraSettings() const
    {
        FBBBPlayerCameraRecoilSettings Settings;
        Settings.ImpulseDegrees = FVector::ZeroVector;
        Settings.RandomDegrees = FVector::ZeroVector;
        return Settings;
    }

    /** @return 当前装备瞄准镜头贡献 无贡献时冲量为零 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual FBBBPlayerCameraRecoilSettings GetAimFireCameraSettings() const
    {
        FBBBPlayerCameraRecoilSettings Settings;
        Settings.ImpulseDegrees = FVector::ZeroVector;
        Settings.RandomDegrees = FVector::ZeroVector;
        return Settings;
    }

    /** @return 当前装备空中镜头冲量倍率 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetAirborneCameraImpulseScale() const
    {
        return 1.0f;
    }

    /** @return 当前装备空中镜头回零倍率 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetAirborneCameraRecoveryScale() const
    {
        return 1.0f;
    }

    /** @return 下蹲目标跟随倍率 无贡献时为 1 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetCrouchedAimFollowScale() const
    {
        return 1.0f;
    }

    /** @return 下蹲后向震动倍率 无贡献时为 1 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetCrouchedBackwardRecoilScale() const
    {
        return 1.0f;
    }

    /** @return 下蹲摇摆幅度倍率 无贡献时为 1 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetCrouchedSwayAmplitudeScale() const
    {
        return 1.0f;
    }

    /** @return 下蹲摇摆频率倍率 无贡献时为 1 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetCrouchedSwayFrequencyScale() const
    {
        return 1.0f;
    }

    /** @return 下蹲镜头冲击倍率 无贡献时为 1 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetCrouchedCameraImpulseScale() const
    {
        return 1.0f;
    }

    /** @return 下蹲镜头回零速度倍率 无贡献时为 1 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetCrouchedCameraRecoveryScale() const
    {
        return 1.0f;
    }

    /** @return 速度为 0 时的轨迹幅度倍率 无贡献时为 1 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetSpeedRecoilScale() const
    {
        return 1.0f;
    }

    /** @return 速度为 0 时的后向震动倍率 无贡献时为 1 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetSpeedBackwardRecoilScale() const
    {
        return 1.0f;
    }

    /** @return 速度为 0 时的镜头冲击倍率 无贡献时为 1 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetSpeedCameraImpulseScale() const
    {
        return 1.0f;
    }

    /** @return 地面水平速度归一化参考 厘米每秒 无贡献时为 350 */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    virtual float GetSpeedRecoilReferenceSpeed() const
    {
        return 350.0f;
    }

    /**
     * 地面水平速度归一化后坐抑制倍率
     * @param MinScale			速度为 0 时的倍率
     * @param ReferenceSpeed	达到后倍率回到 1 的地面水平速度
     * @param GroundSpeed2D		当前地面水平速度
     * @param bOnGround			是否在地面 空中的倍率另算
     * @return 当前移动速度对应的倍率
     */
    UFUNCTION(BlueprintPure, Category = "Equipment|Animation", meta = (BlueprintThreadSafe))
    static float ResolveSpeedRecoilFactor(float MinScale, float ReferenceSpeed, float GroundSpeed2D, bool bOnGround)
    {
        if (!bOnGround)
        {
            return 1.0f;
        }
        if (ReferenceSpeed <= UE_KINDA_SMALL_NUMBER)
        {
            return MinScale;
        }
        const float Alpha = FMath::Clamp(GroundSpeed2D / ReferenceSpeed, 0.0f, 1.0f);
        return FMath::Lerp(MinScale, 1.0f, Alpha);
    }

    /**
     * 只读采样本实例已经发布的曲线 不维护累积或回落状态
     * @param Position	动画 Processor 计算的曲线位置
     * @return 原始曲线值 X 俯仰 Y 偏航
     */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    FVector2D SampleRecoilCurve(float Position) const
    {
        return FVector2D(RecoilPitchCurve.Eval(Position), RecoilYawCurve.Eval(Position));
    }

    /** @return 已发布的后坐力配置与时间事实是否有效 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    bool HasValidRecoilProfile() const
    {
        return !RecoilPitchCurve.IsEmpty() && !RecoilYawCurve.IsEmpty()
            && FMath::IsFinite(RecoilFireInterval) && RecoilFireInterval > 0.0f
            && FMath::IsFinite(RecoilReturnSpeed) && RecoilReturnSpeed > 0.0f
            && FMath::IsFinite(HipRecoilScale) && HipRecoilScale >= 0.0f
            && FMath::IsFinite(AimRecoilScale) && AimRecoilScale >= 0.0f
            && FMath::IsFinite(CrouchedRecoilScale) && CrouchedRecoilScale >= 0.0f
            && FMath::IsFinite(AirborneRecoilScale) && AirborneRecoilScale >= 0.0f
            && FMath::IsFinite(GetTimeSinceLastFireSeconds()) && GetTimeSinceLastFireSeconds() >= 0.0f;
    }

    /** @return 连续两枪的配置间隔 单位秒 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    float GetRecoilFireInterval() const
    {
        return RecoilFireInterval;
    }

    /** @return 停火回落角速度 单位度每秒 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    float GetRecoilReturnSpeed() const
    {
        return RecoilReturnSpeed;
    }

    /** @return 腰射轨迹幅度倍率 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    float GetHipRecoilScale() const
    {
        return HipRecoilScale;
    }

    /** @return 瞄准轨迹幅度倍率 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    float GetAimRecoilScale() const
    {
        return AimRecoilScale;
    }

    /** @return 装备提供的瞄准最小求解距离 单位厘米 */
    float GetMinTargetDistance() const
    {
        return MinTargetDistance;
    }

    /** @return 下蹲轨迹幅度倍率 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    float GetCrouchedRecoilScale() const
    {
        return CrouchedRecoilScale;
    }

    /** @return 空中轨迹幅度倍率 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    float GetAirborneRecoilScale() const
    {
        return AirborneRecoilScale;
    }

    /** @return 是否在持续输入期间保持轨迹点 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    bool HoldsRecoilBetweenShots() const
    {
        return bAutomaticRecoil;
    }

    /** @return 已成立的动作状态是否允许继续连续射击 */
    UFUNCTION(BlueprintPure, Category = "WeaponHandling", meta = (BlueprintThreadSafe))
    bool CanSustainRecoil() const
    {
        return bCanSustainRecoil;
    }

private:
    friend class FBBBEquipmentInitializer;
    friend class FBBBRifleSnapshotProcessor;
    friend class FBBBMeleeAnimationProcessor;
    friend class FBBBPistolAnimationProcessor;
    friend class FBBBRevolverAnimationProcessor;
    friend class FBBBShotgunAnimationProcessor;
    friend class FBBBSMGAnimationProcessor;
    friend class FBBBSniperAnimationProcessor;
    friend class FBBBLMGAnimationProcessor;
    friend class FBBBMinigunAnimationProcessor;

    /**
     * 发布轨迹配置与基本射击许可快照
     * @param PitchCurve 垂直角度曲线
     * @param YawCurve 水平角度曲线
     * @param FireInterval 两枪间隔 单位秒
     * @param ReturnSpeed 回落角速度
     * @param HipScale 腰射倍率
     * @param AimScale 瞄准倍率
     * @param CrouchedScale 下蹲倍率
     * @param AirborneScale 空中倍率
     * @param bAutomatic 是否连续射击
     * @param bCanSustain 当前射击许可
     * @param bRefresh 装备时刷新配置副本
     * @return 无
     */
    void PublishRecoilFacts(const FRuntimeFloatCurve &PitchCurve, const FRuntimeFloatCurve &YawCurve,
        float FireInterval, float ReturnSpeed,
        float HipScale, float AimScale, float CrouchedScale, float AirborneScale,
        bool bAutomatic, bool bCanSustain, bool bRefresh)
    {
        if (bRefresh || !bRecoilProfileInitialized)
        {
            RecoilPitchCurve = *PitchCurve.GetRichCurveConst();
            RecoilYawCurve = *YawCurve.GetRichCurveConst();
            bRecoilProfileInitialized = true;
        }
        RecoilFireInterval = FireInterval;
        RecoilReturnSpeed = ReturnSpeed;
        HipRecoilScale = HipScale;
        AimRecoilScale = AimScale;
        CrouchedRecoilScale = CrouchedScale;
        AirborneRecoilScale = AirborneScale;
        bAutomaticRecoil = bAutomatic;
        bCanSustainRecoil = bCanSustain;
    }

    /** 游戏线程消费的垂直轨迹副本 */
    FRichCurve RecoilPitchCurve;
    /** 游戏线程消费的水平轨迹副本 */
    FRichCurve RecoilYawCurve;
    /** 连续两枪的配置间隔 单位秒 */
    float RecoilFireInterval = 0.2f;
    /** 停火回落角速度 */
    float RecoilReturnSpeed = 12.0f;
    /** 当前姿态幅度倍率 */
    float HipRecoilScale = 1.0f;
    float AimRecoilScale = 1.0f;
    float CrouchedRecoilScale = 1.0f;
    float AirborneRecoilScale = 1.0f;
    /** 射击与配置基本事实 */
    bool bAutomaticRecoil = false;
    bool bCanSustainRecoil = false;
    bool bRecoilProfileInitialized = false;

    /**
     * 一次性发布本帧装备动画事实
     * @param Facts	装备动画系统计算完成的事实
     * @return 无
     */
    void PublishAnimationFacts(const FBBBEquipmentAnimationFacts &Facts);

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Equipment|Animation", meta = (AllowPrivateAccess = "true"))
    FBBBEquipmentAnimationFacts AnimationFacts;

    /** 装备初始化时发布的瞄准最小求解距离 */
    float MinTargetDistance = 120.0f;
};
