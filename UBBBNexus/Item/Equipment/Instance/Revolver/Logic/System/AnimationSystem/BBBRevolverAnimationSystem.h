#pragma once

class ABBBRevolverEquipment;

/** 按当前动作更新装备动画 同时提供角色握持时要用的姿势数据 */
class FBBBRevolverAnimationSystem final
{
public:
    /** @param Equipment	要停止播放动画的装备 @return 无 */
    static void Stop(ABBBRevolverEquipment &Equipment);
    /** @param Equipment	本轮要更新动画的装备 @return 无 */
    static void Update(ABBBRevolverEquipment &Equipment);
};
