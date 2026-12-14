#pragma once

struct FBBBRifleAnimationUpdateContext;

/** 把本帧姿势和玩法结果发布到动画实例. */
class FBBBRifleSnapshotProcessor final
{
public:
    static void Update(FBBBRifleAnimationUpdateContext &Context);
};
