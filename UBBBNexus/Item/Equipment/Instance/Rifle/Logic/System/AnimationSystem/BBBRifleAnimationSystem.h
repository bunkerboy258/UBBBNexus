#pragma once

class ABBBRifleEquipment;

/** 先计算游戏线程上的姿势目标 再将动作变化和姿势快照交给动画层. */
class FBBBRifleAnimationSystem final
{
public:
    /** @param Equipment	要停止播放动画的装备 @return 无 */
    static void Stop(ABBBRifleEquipment &Equipment);
    /** @param Equipment	本轮要更新动画的装备 @return 无 */
    static void Update(ABBBRifleEquipment &Equipment);
};
