#pragma once

struct FBBBRifleActionUpdateContext;

/** 先处理本帧的动作许可. 换弹状态更新后再判断主动作请求. */
class FBBBRiflePrimaryActionProcessor final
{
public:
    static void UpdatePermission(FBBBRifleActionUpdateContext &Context);
    static void Update(FBBBRifleActionUpdateContext &Context);
};
