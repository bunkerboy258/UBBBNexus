#pragma once

class UAnimMontage;
struct FBBBRifleAnimationUpdateContext;

/** 角色蒙太奇按 Slot 提交给角色. 装备蒙太奇交给装备自己的动画实例. */
class FBBBRiflePresentationProcessor final
{
public:
    /**
     * @param Context	本次更新上下文
     * @param Montage	覆盖对应槽位的角色蒙太奇
     * @return 无
     */
    static void SubmitCharacterMontage(const FBBBRifleAnimationUpdateContext &Context, UAnimMontage *Montage);

    /** @param Context	本次更新上下文 @param Montage	装备蒙太奇 @return 无 */
    static void PlayEquipmentMontage(const FBBBRifleAnimationUpdateContext &Context, UAnimMontage *Montage);

    /** @param Context	本次更新上下文 @return 无 */
    static void PlayFire(const FBBBRifleAnimationUpdateContext &Context);
};
