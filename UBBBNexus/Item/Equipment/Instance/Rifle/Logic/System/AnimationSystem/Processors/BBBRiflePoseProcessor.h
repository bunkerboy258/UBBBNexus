#pragma once

struct FBBBRifleAnimationUpdateContext;

/** 从装备网格读取姿势目标并转换到角色动画所需的坐标空间. 目标无效时清空旧值. */
class FBBBRiflePoseProcessor final
{
public:
    /** @param Context	本次更新上下文 @return 无 */
    static void Update(FBBBRifleAnimationUpdateContext &Context);
};
