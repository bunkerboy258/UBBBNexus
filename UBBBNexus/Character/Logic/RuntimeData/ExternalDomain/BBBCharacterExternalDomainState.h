#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/ExternalDomain/States/BBBCharacterNetworkIdentityState.h"
#include "BBBWork/UBBBNexus/Character/Logic/RuntimeData/ExternalDomain/States/BBBCharacterWorldState.h"
#include "BBBCharacterExternalDomainState.generated.h"

class FBBBCharacterUpdatePipeline;

/** 保存本轮各系统共用的时间和角色身份 由角色主管线更新 */
USTRUCT()
struct FBBBCharacterExternalDomainState final
{
    GENERATED_BODY()

public:
    /** @return 当前帧世界快照 */
    const FBBBCharacterWorldState &ReadWorldState() const
    {
        return WorldState;
    }

    /** @return 当前帧网络身份快照 */
    const FBBBCharacterNetworkIdentityState &ReadNetworkIdentityState() const
    {
        return NetworkIdentityState;
    }

private:
    friend class FBBBCharacterUpdatePipeline;
#if WITH_DEV_AUTOMATION_TESTS
    friend class FBBBCharacterItemSystemTest;
    friend class FBBBCharacterItemRegionsTest;
    friend class FBBBMeleeWindowTest;
    friend class FBBBItemCatalogTest;
#endif

    /** 当前帧世界快照 */
    UPROPERTY(Transient)
    FBBBCharacterWorldState WorldState;

    /** 当前帧网络身份快照 */
    UPROPERTY(Transient)
    FBBBCharacterNetworkIdentityState NetworkIdentityState;
};
