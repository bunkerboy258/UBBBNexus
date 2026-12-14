
#pragma once
#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AimSystem/DomainData/States/BBBAimState.h"
#include "BBBAimDomainState.generated.h"

class FBBBCharacterAimSystem;
class FBBBCharacterAimStateProcessor;
class FBBBCharacterAimTargetProcessor;
class FBBBCharacterParseSystem;

USTRUCT(BlueprintType)
/** 保存角色的瞄准结果 其他系统从这里读取 */
struct FBBBAimDomainState final
{
    GENERATED_BODY()

public:
    /** @return 角色当前瞄准状态 */
    const FBBBAimState &ReadAimState() const
    {
        return AimState;
    }

private:
    friend class FBBBCharacterAimSystem;
    friend class FBBBCharacterAimStateProcessor;
    friend class FBBBCharacterAimTargetProcessor;
    friend class FBBBCharacterParseSystem;

    /** 角色当前瞄准状态 */
    UPROPERTY(Transient)
    FBBBAimState AimState;
};
