#pragma once

struct FBBBRifleAnimationUpdateContext;

/** 比较当前动作与上次动画快照. 仅在动作切换时请求蒙太奇 每帧发布动画图所需数据. */
class FBBBRifleAnimationProcessor final
{
public:
    /** @param Context	本次更新上下文 @return 无 */
    static void Update(FBBBRifleAnimationUpdateContext &Context);

    /** @param Context	卸下前的更新上下文 @return 无 */
    static void Stop(FBBBRifleAnimationUpdateContext &Context);
};
