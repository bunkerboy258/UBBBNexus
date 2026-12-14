#pragma once

struct FBBBRifleActionUpdateContext;

/** 记录本帧装备请求. 镜像保留已经同步的显隐结果. */
class FBBBRifleEquipProcessor final
{
public:
    static void Update(FBBBRifleActionUpdateContext &Context);
};
