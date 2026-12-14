#pragma once

#include "CoreMinimal.h"

/** 各处理器引用的组名 执行先后要看 ProcessingPhase 和 ExecuteAfter 或 ExecuteBefore */
namespace BBBMassProcessingGroups
{
    // 同名组可以出现在不同阶段 例如小怪在 PrePhysics 解析 弹丸在 FrameEnd 解析
    inline const FName Parse = TEXT("BBBMassParse");
    inline const FName Initialization = TEXT("BBBMassInitialization");
    inline const FName Decision = TEXT("BBBMassDecision");
    inline const FName Movement = TEXT("BBBMassMovement");
    inline const FName Collision = TEXT("BBBMassCollision");
    // 小怪的生命计算在 Decision 组 这里的 Damage 还用于后续受伤表现
    inline const FName Damage = TEXT("BBBMassDamage");
    inline const FName Network = TEXT("BBBMassNetwork");
    inline const FName Presentation = TEXT("BBBMassPresentation");
    inline const FName Lifetime = TEXT("BBBMassLifetime");
}
