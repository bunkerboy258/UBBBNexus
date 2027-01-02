#pragma once

struct FBBBCharacterCameraContext;

/** 从角色姿态计算稳定眼位 */
class FBBBFirstPersonProcessor final
{
public:
    /** @param Context	本帧角色相机上下文 @return 无 */
    static void Update(FBBBCharacterCameraContext &Context);
};
