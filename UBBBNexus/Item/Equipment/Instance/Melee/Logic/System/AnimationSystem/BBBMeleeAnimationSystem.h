#pragma once
class ABBBMeleeEquipment;
/** 按当前动作更新装备动画 */
class FBBBMeleeAnimationSystem final
{
public:
    /** @param Equipment	要停止播放动画的装备 @return 无 */
    static void Stop(ABBBMeleeEquipment &Equipment);
    /** @param Equipment	本轮要更新动画的装备 @return 无 */
    static void Update(ABBBMeleeEquipment &Equipment);
};
