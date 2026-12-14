#pragma once

#include "BBBMonsterReplicationItem.h"

/** 单条传输记录 当前结果与生命周期分开调度 */
struct FBBBMonsterStreamRecord final
{
    enum class EKind : uint8
    {
        Birth,
        Motion,
        InitialDamage,
        Damage,
        Forget
    };

    FBBBMonsterReplicationItem Action;
    FBBBMonsterDamageTotals Damage;
    /** 本关地图预加载烘焙清单中的 1 字节僵尸类型索引（MAX_uint8 表示未初始化/非法） */
    uint8 MonsterTypeIndex = MAX_uint8;
    EKind Kind = EKind::Motion;

    bool Serialize(FArchive& Ar, UPackageMap* PackageMap);
};
