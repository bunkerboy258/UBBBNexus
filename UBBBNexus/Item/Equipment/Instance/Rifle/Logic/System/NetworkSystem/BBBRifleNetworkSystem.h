#pragma once

class ABBBRifleEquipment;

/** 根据持有者的控制权和房主身份决定是否需要发送结果 */
class FBBBRifleNetworkSystem final
{
public:
    /** @param Equipment	检查发送条件的装备 @return 无 */
    static void Update(ABBBRifleEquipment &Equipment);
};
