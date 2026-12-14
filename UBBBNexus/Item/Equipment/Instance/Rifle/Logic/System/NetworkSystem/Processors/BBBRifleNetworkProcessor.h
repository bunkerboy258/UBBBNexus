#pragma once

struct FBBBRifleNetworkUpdateContext;

/** 按持有代次比较动作结果与发布记录. 只在对应消息被接受后推进该项记录. */
class FBBBRifleNetworkProcessor final
{
public:
    /** @param Context	本帧已生成的结果 @return 无 */
    static void Update(FBBBRifleNetworkUpdateContext &Context);
};
