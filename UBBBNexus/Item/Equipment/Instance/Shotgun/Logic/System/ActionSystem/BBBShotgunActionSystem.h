#pragma once

class ABBBShotgunEquipment;

/** 把持有角色和装备数据交给动作处理器 */
class FBBBShotgunActionSystem final
{
public:
    /** @param Equipment	本轮要更新动作的装备 @return 无 */
    static void Update(ABBBShotgunEquipment &Equipment);
};
