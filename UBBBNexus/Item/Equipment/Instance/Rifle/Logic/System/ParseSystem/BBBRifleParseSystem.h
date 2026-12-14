#pragma once

class ABBBRifleEquipment;

/** 在本帧动作更新前选择解析路径. 控制端消费本地请求 镜像消费接收到的结果. */
class FBBBRifleParseSystem final
{
public:
    /** @param Equipment	等待解析输入的装备 @return 无 */
    static void Update(ABBBRifleEquipment &Equipment);
};
