#pragma once

class ABBBRifleEquipment;

/** 把本轮收到的输入分给对应的动作和显示状态 */
class FBBBRifleParseSystem final
{
public:
    /** @param Equipment	等待解析输入的装备 @return 无 */
    static void Update(ABBBRifleEquipment &Equipment);
};
