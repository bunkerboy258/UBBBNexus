#pragma once
#include "CoreMinimal.h"
struct FBBBCharacterAppearanceConfig;
struct FBBBCharacterAppearanceStyleState;
struct FBBBCharacterAppearanceUpdateContext;
struct FBBBWearableCatalogEntry;
/** 角色外观的Selection职责 */
class FBBBCharacterAppearanceSelectionProcessor final
{
public:
    static bool CanWear(const FBBBCharacterAppearanceConfig &Config, const FBBBCharacterAppearanceStyleState &Style,
        const FBBBWearableCatalogEntry &Entry, FName WearSlot);
    /** @param Context 本次更新依赖 @return 无 */
    void Update(FBBBCharacterAppearanceUpdateContext &Context) const;
};
