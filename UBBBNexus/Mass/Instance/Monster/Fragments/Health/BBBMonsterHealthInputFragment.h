#pragma once

#include "MassEntityTypes.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassInputSlot.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Input/LocalControl/Health/FBBBMonsterDamageLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Input/RemoteMessage/Health/FBBBMonsterDamageTotalsRemoteMessagePacket.h"
#include "BBBMonsterHealthInputFragment.generated.h"

/** 分开存放本机的逐次命中和远端发来的累计值 */
USTRUCT()
struct ABBB_EVAC_API FBBBMonsterHealthInputFragment final : public FMassFragment
{
    GENERATED_BODY()

    TBBBMassInputSlot<FBBBMonsterDamageLocalControlPacket> Damage;
    TBBBMassInputSlot<FBBBMonsterDamageTotalsRemoteMessagePacket> RemoteDamage;

    template<typename TPacket>
    TBBBMassInputSlot<TPacket>& GetSlot()
    {
        if constexpr (std::is_same_v<TPacket, FBBBMonsterDamageLocalControlPacket>)
        {
            return Damage;
        }
        else
        {
            static_assert(std::is_same_v<TPacket, FBBBMonsterDamageTotalsRemoteMessagePacket>);
            return RemoteDamage;
        }
    }
};

/** 覆盖快照含动态贡献数组 必须深拷贝而非按字节复制 */
template<>
struct TStructOpsTypeTraits<FBBBMonsterHealthInputFragment>
    : TStructOpsTypeTraitsBase2<FBBBMonsterHealthInputFragment>
{
    enum
    {
        WithCopy = true
    };
};

template<>
struct TMassFragmentTraits<FBBBMonsterHealthInputFragment>
{
    enum
    {
        AuthorAcceptsItsNotTriviallyCopyable = true
    };
};
