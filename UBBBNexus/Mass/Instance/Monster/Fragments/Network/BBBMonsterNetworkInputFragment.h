#pragma once

#include "MassEntityTypes.h"
#include "BBBWork/UBBBNexus/Mass/Core/BBBMassInputSlot.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Input/AuthorityFact/Network/FBBBMonsterStateAuthorityFactPacket.h"
#include "BBBMonsterNetworkInputFragment.generated.h"

/** 暂存房主发来的行动状态 等解析时再更新这只小怪 */
USTRUCT()
struct ABBB_EVAC_API FBBBMonsterNetworkInputFragment final : public FMassFragment
{
    GENERATED_BODY()

    TBBBMassInputSlot<FBBBMonsterStateAuthorityFactPacket> State;

    template<typename TPacket>
    TBBBMassInputSlot<TPacket>& GetSlot()
    {
        static_assert(std::is_same_v<TPacket, FBBBMonsterStateAuthorityFactPacket>);
        return State;
    }
};
