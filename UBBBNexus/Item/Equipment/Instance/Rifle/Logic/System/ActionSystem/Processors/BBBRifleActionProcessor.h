#pragma once

struct FBBBRifleRuntimeData;
struct FBBBRifleActionUpdateContext;
class UBBBRifleDefinition;

/** 消费本轮请求并维护动作状态. 镜像使用已收到的动作序号 不重复执行本地操作判断. */
class FBBBRifleActionProcessor final
{
public:
    /** @param Context	本次更新上下文 @return 无 */
    static void Update(FBBBRifleActionUpdateContext &Context);

    /** @param Data	步枪运行时数据 @param Definition	步枪静态配置 @return 无 */
    static void Initialize(FBBBRifleRuntimeData &Data, const UBBBRifleDefinition &Definition);

    /** @param Data	步枪运行时数据 @return 无 */
    static void Stop(FBBBRifleRuntimeData &Data);

private:
    /** @param Context	本机枪口与控制权上下文 @return 无 */
    static void SpawnProjectile(FBBBRifleActionUpdateContext& Context);
};
