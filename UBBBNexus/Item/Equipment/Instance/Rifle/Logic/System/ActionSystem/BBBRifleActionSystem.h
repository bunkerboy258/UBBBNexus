#pragma once

class ABBBRifleEquipment;
struct FBBBRifleActionUpdateContext;

/** 收集持有角色和装备实例的本帧依赖. 将本地控制或镜像身份交给动作处理器. */
class FBBBRifleActionSystem final
{
public:
    /** @param Equipment	本轮要更新动作的装备 @return 无 */
    static void Update(ABBBRifleEquipment &Equipment);

    /** 使用已组装的本帧上下文 按固定顺序执行动作处理器. */
    static void Update(FBBBRifleActionUpdateContext &Context);
};
