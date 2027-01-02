#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/DomainData/States/BBBCharacterViewState.h"
#include "BBBCharacterCameraDomainState.generated.h"

/** 当前角色的本地相机领域 */
USTRUCT()
struct FBBBCharacterCameraDomainState final
{
    GENERATED_BODY()
    friend class FBBBCharacterViewProcessor;
    friend class FBBBFirstPersonProcessor;
private:
    UPROPERTY(Transient)
    FBBBCharacterViewState View;
public:
    /** @return 当前本地观察状态 */
    const FBBBCharacterViewState &ReadCharacterViewState() const
    {
        return View;
    }
};
