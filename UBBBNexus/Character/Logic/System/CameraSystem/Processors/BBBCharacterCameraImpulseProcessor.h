#pragma once

struct FBBBCharacterCameraContext;

/** 处理真实后坐和独立视觉冲击 */
class FBBBCharacterCameraImpulseProcessor final
{
public:
    /** @param Context	本帧角色相机上下文 @return 无 */
    static void Update(FBBBCharacterCameraContext &Context);
};
