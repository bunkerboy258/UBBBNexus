#pragma once

#include "CoreMinimal.h"
#include "BBBCharacterCameraState.generated.h"

class ABBBPlayerCameraSystem;

/** 角色等待相机系统消费的表现输入状态 */
USTRUCT()
struct FBBBCharacterCameraState final
{
    GENERATED_BODY()

    /** 当前请求链接的输出 */
    TWeakObjectPtr<ABBBPlayerCameraSystem> Output;

    /** 本地表现冲量 */
    FVector Impulse = FVector::ZeroVector;
    /** 最新冲量的序号 */
    uint64 ImpulseRevision = 0;
    /** 切换请求序号 */
    uint64 SwitchRevision = 0;
};
