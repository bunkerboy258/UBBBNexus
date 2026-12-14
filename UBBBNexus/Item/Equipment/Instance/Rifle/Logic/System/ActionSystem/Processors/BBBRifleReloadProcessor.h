#pragma once

struct FBBBRifleActionUpdateContext;

/** 维护换弹开始、完成和中断. 两个蒙太奇由 ReloadAnimationProcessor 触发. */
class FBBBRifleReloadProcessor final
{
public:
    static void Update(FBBBRifleActionUpdateContext &Context);
};
