#pragma once
#include "CoreMinimal.h"
struct FBBBCharacterAppearanceUpdateContext;
/** 按角色实际穿戴的物品选择显示部件 空位使用基础外观 */
class FBBBCharacterAppearanceSelectionProcessor final
{
public:
    /** @param Context 本次更新依赖 @return 无 */
    void Update(FBBBCharacterAppearanceUpdateContext &Context) const;
};
