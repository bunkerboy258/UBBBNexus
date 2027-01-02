#pragma once

struct FBBBCharacterCameraContext;

/** 平滑站蹲过渡并计算观察高度 */
class FBBBViewHeightProcessor final
{
public:
    /** @param Context	本帧角色相机上下文 @return 无 */
    static void Update(FBBBCharacterCameraContext &Context);
};
