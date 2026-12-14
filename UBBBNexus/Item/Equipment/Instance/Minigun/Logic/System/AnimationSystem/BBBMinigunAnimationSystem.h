#pragma once

class ABBBMinigunEquipment;

/** 按当前动作更新装备动画 同时提供角色握持时要用的姿势数据 */
class FBBBMinigunAnimationSystem final
{
public:
    /** @param Equipment	要停止播放动画的装备 @return 无 */
    static void Stop(ABBBMinigunEquipment &Equipment);
    /** @param Equipment	本轮要更新动画的装备 @return 无 */
    static void Update(ABBBMinigunEquipment &Equipment);
};
