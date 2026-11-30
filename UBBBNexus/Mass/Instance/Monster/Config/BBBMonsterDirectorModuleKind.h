#pragma once
#include "CoreMinimal.h"
#include "BBBMonsterDirectorModuleKind.generated.h"

/** 地图导演工具放置的模块用途 */
UENUM()
enum class EBBBMonsterDirectorModuleKind : uint8
{
    PlacedMonster UMETA(DisplayName = "单个僵尸"),
    Region UMETA(DisplayName = "刷怪区域"),
    Trigger UMETA(DisplayName = "尸潮触发器")
};
