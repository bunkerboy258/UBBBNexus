#pragma once

class ABBBRifleEquipment;

/** 根据持有角色的控制权和权威身份决定是否运行观察处理器. 客机镜像只接收结果. */
class FBBBRifleNetworkSystem final
{
public:
    /** @param Equipment	检查发送条件的装备 @return 无 */
    static void Update(ABBBRifleEquipment &Equipment);
};
