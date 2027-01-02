#pragma once

#include "CoreMinimal.h"

/** 当前本地观察方式 不参与角色复制 */
enum class EBBBCharacterCameraMode : uint8
{
    None,
    FirstPerson,
    ThirdPerson
};
