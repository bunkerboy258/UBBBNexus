#pragma once
#include "CoreMinimal.h"
struct FBBBCharacterAppearanceUpdateContext;
/** 把选好的身体部件和附件显示出来 成功后再记录版本 */
class FBBBCharacterAppearanceDisplayProcessor final
{
public:
    /** @param Context 本次更新依赖 @return 无 */
    void Update(FBBBCharacterAppearanceUpdateContext &Context) const;
    /** @param Context	关闭依赖 @return 无 */
    static void Shutdown(FBBBCharacterAppearanceUpdateContext &Context);
};
