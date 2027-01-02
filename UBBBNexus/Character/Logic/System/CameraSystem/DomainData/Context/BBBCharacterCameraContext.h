#pragma once
#include "CoreMinimal.h"

struct FBBBCharacterRuntimeData;
class ABBBPlayerCameraSystem;

/** 物理结束后仅供当前帧使用 */
struct FBBBCharacterCameraContext final
{
    FBBBCharacterRuntimeData &Data;
    ABBBPlayerCameraSystem &Output;
    float DeltaSeconds;
    FRotator Rotation = FRotator::ZeroRotator;
    FVector Location = FVector::ZeroVector;
    float AimAlpha = 0;
    float CrouchAlpha = 0;
};
