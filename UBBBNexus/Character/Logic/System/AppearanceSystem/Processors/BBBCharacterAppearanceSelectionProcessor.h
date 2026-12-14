#pragma once
#include "CoreMinimal.h"
struct FBBBCharacterAppearanceConfig;
struct FBBBCharacterAppearanceStyleState;
struct FBBBCharacterAppearanceUpdateContext;
struct FBBBWearableCatalogEntry;
/** 按角色实际穿戴的物品选择显示部件 空位使用基础外观 */
class FBBBCharacterAppearanceSelectionProcessor final
{
public:
    static bool CanWear(const FBBBCharacterAppearanceConfig &Config, const FBBBCharacterAppearanceStyleState &Style,
        const FBBBWearableCatalogEntry &Entry, FName WearSlot);
    /** @param Context 本次更新依赖 @return 无 */
    void Update(FBBBCharacterAppearanceUpdateContext &Context) const;
};
