#pragma once

#include "UObject/StrongObjectPtr.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Input/LocalControl/Spawn/FBBBProjectileSpawnLocalControlPacket.h"

class UMassEntityConfigAsset;

/** 同一个实体模板的出生输入放在一批 模板引用一直保留到世界帧尾 */
struct FBBBMassProjectileSpawnBatch final
{
    TStrongObjectPtr<const UMassEntityConfigAsset> Config;
    TArray<FBBBProjectileSpawnLocalControlPacket> Packets;
};
