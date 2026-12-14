#pragma once
struct FBBBCharacterAppearanceUpdateContext;
/** 读取本轮收到的外观修改请求 更新对应实例的外观参数 */
class FBBBCharacterAppearanceInputProcessor final
{
public:
    /** @param Context 本次更新依赖 @return 无 */
    void Update(FBBBCharacterAppearanceUpdateContext &Context) const;
    /** @param Context	关闭依赖 @return 无 */
    static void Shutdown(FBBBCharacterAppearanceUpdateContext &Context);
};
