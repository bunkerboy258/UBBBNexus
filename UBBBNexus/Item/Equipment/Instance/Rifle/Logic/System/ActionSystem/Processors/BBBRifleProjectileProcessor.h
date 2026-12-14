#pragma once

struct FBBBRifleActionUpdateContext;

/** 向 Mass 提交实体创建请求. 本机与镜像共用同一条创建路径. */
class FBBBRifleProjectileProcessor final
{
public:
    static void SpawnProjectile(FBBBRifleActionUpdateContext &Context);
};
