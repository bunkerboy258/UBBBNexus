#pragma once

#include "MassEntityTypes.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassInputSlot.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Input/LocalControl/Spawn/FBBBProjectileSpawnLocalControlPacket.h"
#include "BBBProjectileSpawnInputFragment.generated.h"

/** 实体拿到后先在这里接收出生数据 等解析时再写入运动和显示状态 */
USTRUCT()
struct ABBB_EVAC_API FBBBProjectileSpawnInputFragment final : public FMassFragment
{
    GENERATED_BODY()

    TBBBMassInputSlot<FBBBProjectileSpawnLocalControlPacket> Spawn;

    template<typename TPacket>
    TBBBMassInputSlot<TPacket>& GetSlot()
    {
        static_assert(std::is_same_v<TPacket, FBBBProjectileSpawnLocalControlPacket>);
        return Spawn;
    }
};

template<>
struct TStructOpsTypeTraits<FBBBProjectileSpawnInputFragment>
    : TStructOpsTypeTraitsBase2<FBBBProjectileSpawnInputFragment>
{
    enum { WithCopy = true };
};

template<>
struct TMassFragmentTraits<FBBBProjectileSpawnInputFragment>
{
    enum { AuthorAcceptsItsNotTriviallyCopyable = true };
};
