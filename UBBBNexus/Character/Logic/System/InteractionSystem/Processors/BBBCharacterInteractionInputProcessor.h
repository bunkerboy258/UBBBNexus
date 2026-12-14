#pragma once
struct FBBBCharacterInteractionUpdateContext;
/** 将角色的主次行为请求和动画通知转交给装备 */
class FBBBCharacterInteractionInputProcessor final
{
public:
    /**
     * 在交互系统 UpdateUsage 的最后阶段转交请求并清空对应的待处理记录
     * @param Context	提供当前角色和待处理输入所在的运行时黑板
     * @return 无
     */
    void Update(FBBBCharacterInteractionUpdateContext &Context) const;
};
