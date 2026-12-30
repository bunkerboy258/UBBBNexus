#pragma once

#include "CoreMinimal.h"

class ABBBRifleEquipment;
class UAnimMontage;
struct FBBBRifleAnimationUpdateContext;

/** 角色蒙太奇按 Slot 提交给角色. 装备蒙太奇交给装备自己的动画实例. */
class FBBBRiflePresentationProcessor final
{
public:
    /** 应用显隐结果并响应装备与主动作序号. */
    static void Update(FBBBRifleAnimationUpdateContext &Context);

    /** 逐次派发本机蓝图事件. 同帧多次事件不能合并成一次蒙太奇播放. */
    static void EmitShot(ABBBRifleEquipment &Equipment, const FTransform &MuzzleTransform);

    /**
     * @param Context	本次更新上下文
     * @param Montage	覆盖对应槽位的角色蒙太奇
     * @return 无
     */
    static void SubmitCharacterMontage(const FBBBRifleAnimationUpdateContext &Context, UAnimMontage *Montage);

    /** @param Context	本次更新上下文 @param Montage	装备蒙太奇 @param Entry	接入时刻 @return 无 */
    static void PlayEquipmentMontage(const FBBBRifleAnimationUpdateContext &Context, UAnimMontage *Montage, float Entry = 0.0f);

    /** @param Context	本次更新上下文 @return 无 */
    static void PlayFire(const FBBBRifleAnimationUpdateContext &Context);
};
