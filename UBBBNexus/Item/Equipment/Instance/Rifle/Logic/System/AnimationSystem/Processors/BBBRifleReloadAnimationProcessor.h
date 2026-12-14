#pragma once

struct FBBBRifleAnimationUpdateContext;

/** 观察换弹序号并协调角色与装备蒙太奇. 区分正常完成和中断. */
class FBBBRifleReloadAnimationProcessor final
{
public:
    static void Update(FBBBRifleAnimationUpdateContext &Context);
    static void Stop(FBBBRifleAnimationUpdateContext &Context);
};
