#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "BBBCharacterRescueNetworkObservationState.generated.h"

/** 记住上次已发送的救援操作和状态版本 */
USTRUCT()
struct FBBBCharacterRescueNetworkObservationState final
{
    GENERATED_BODY()

    /** 已发送离散投送事实 */
    uint64 DeliverySerial = 0;

    /** 已发送救援状态版本 */
    uint64 Revision = 0;

};
