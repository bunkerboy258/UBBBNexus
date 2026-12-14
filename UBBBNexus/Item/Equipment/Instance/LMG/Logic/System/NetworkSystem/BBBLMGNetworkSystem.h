#pragma once

class ABBBLMGEquipment;

/** 根据持有者的控制权和房主身份决定是否需要发送结果 */
class FBBBLMGNetworkSystem final
{
public:
    /** @param Equipment	检查发送条件的装备 @return 无 */
    static void Update(ABBBLMGEquipment &Equipment);
};
