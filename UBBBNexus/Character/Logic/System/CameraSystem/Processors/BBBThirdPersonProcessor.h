#pragma once

struct FBBBCharacterCameraContext;

/** 更新越肩构图和瞄准景深 */
class FBBBThirdPersonProcessor final
{
public:
    /** @param Context	本帧角色相机上下文 @return 无 */
    static void Update(FBBBCharacterCameraContext &Context);
};
