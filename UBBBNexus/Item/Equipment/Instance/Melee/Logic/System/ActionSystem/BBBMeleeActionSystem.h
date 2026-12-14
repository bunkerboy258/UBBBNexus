#pragma once
class ABBBMeleeEquipment;
/** 把持有角色和装备数据交给动作处理器 动作更新后再检查接触区间 */
class FBBBMeleeActionSystem final
{
public:
    /** @param Equipment	本轮要更新动作的装备 @return 无 */
    static void Update(ABBBMeleeEquipment &Equipment);
};
