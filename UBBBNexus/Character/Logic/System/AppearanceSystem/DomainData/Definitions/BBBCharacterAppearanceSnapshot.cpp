#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/DomainData/Definitions/BBBCharacterAppearanceSnapshot.h"
#include "BBBWork/UBBBNexus/Character/Config/Item/BBBCharacterItemConfig.h"

bool FBBBCharacterAppearanceSnapshot::IsValid() const
{
    return Revision > 0 && Parts.Num() == FBBBCharacterItemConfig::WearSlots.Num();
}
