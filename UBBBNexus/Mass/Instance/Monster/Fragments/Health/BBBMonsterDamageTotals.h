#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/HitReaction/BBBMonsterHitRegion.h"
#include "BBBMonsterPartDamage.h"
#include "BBBMonsterStaggerContribution.h"
#include "BBBMonsterDestructionContribution.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/HitReaction/BBBMonsterHitResult.h"
#include "BBBMonsterDamageTotals.generated.h"

/** 一个玩家对一代小怪已经造成的累计伤害 不是单次命中事件 */
USTRUCT()
struct FBBBMonsterDamageTotals final
{
    GENERATED_BODY()

    /** 同一局内由 PlayerState 提供的稳定玩家身份 */
    UPROPERTY()
    int32 PlayerId = INDEX_NONE;

    /** 累计有效伤害 只增不减 */
    UPROPERTY()
    FBBBMonsterPartDamage Parts;

    /** 同一有效命中成立的八区毁伤贡献 */
    UPROPERTY()
    FBBBMonsterDestructionContribution Destruction;

    /** 最近有效命中的服务器世界时间 不保存中间命中 */
    UPROPERTY()
    double LastHitTime = -10.0;

    /** 最近有效命中的部位 */
    UPROPERTY()
    EBBBMonsterHitRegion LastHitRegion = EBBBMonsterHitRegion::Torso;

    /** 最近有效命中成立时的来源位置 不更新为射手后续位置 */
    UPROPERTY()
    FVector LastSourcePosition = FVector::ZeroVector;

    /** 最近命中是否提供有效来源位置 */
    UPROPERTY()
    bool bHasSourcePosition = false;

    /** 子弹来源已成立的当前踉跄结果 镜像不重新抽概率 */
    UPROPERTY()
    FBBBMonsterStaggerContribution Stagger;

    /** 房主世界来源最近一次连续震撼的服务器起止时间 */
    UPROPERTY()
    double ShockStartedAt = 0.0;

    UPROPERTY()
    double ShockEndsAt = 0.0;

    /** 房主已成立的余燃到期时间 */
    UPROPERTY()
    double BurnEndsAt = 0.0;

    /** 世界来源由房主独占写入 与同一投掷者的枪伤分别合并 */
    UPROPERTY()
    bool bWorldSource = false;

    /** 本来源最近一次已结算的身体响应 */
    UPROPERTY()
    FBBBMonsterHitResult LastHitResult;

    int64 WriterKey() const
    {
        return bWorldSource ? (int64(1) << 32) + uint32(PlayerId) : PlayerId;
    }

    bool IsValid() const
    {
        return (PlayerId >= 0 || bWorldSource) && Parts.IsValid()
            && FMath::IsFinite(LastHitTime) && LastHitRegion <= EBBBMonsterHitRegion::RightLeg
            && !LastSourcePosition.ContainsNaN() && Stagger.IsValid() && LastHitResult.IsValid()
            && FMath::IsFinite(ShockStartedAt) && ShockStartedAt >= 0.0
            && FMath::IsFinite(ShockEndsAt) && ShockEndsAt >= ShockStartedAt
            && FMath::IsFinite(BurnEndsAt) && BurnEndsAt >= 0.0
            && (bWorldSource || (ShockEndsAt == 0.0 && BurnEndsAt == 0.0));
    }

    bool operator==(const FBBBMonsterDamageTotals& Other) const
    {
        return PlayerId == Other.PlayerId && bWorldSource == Other.bWorldSource && Parts == Other.Parts
            && LastHitTime == Other.LastHitTime && LastHitRegion == Other.LastHitRegion
            && LastSourcePosition == Other.LastSourcePosition && bHasSourcePosition == Other.bHasSourcePosition
            && LastHitResult == Other.LastHitResult && Stagger == Other.Stagger && Destruction == Other.Destruction
            && ShockStartedAt == Other.ShockStartedAt && ShockEndsAt == Other.ShockEndsAt
            && BurnEndsAt == Other.BurnEndsAt;
    }

    /**
     * @param Other	同一来源对当前小怪的另一份累计记录
     * @return 无
     */
    void Merge(const FBBBMonsterDamageTotals& Other)
    {
        const auto SavedHit = LastHitResult.Sequence >= Other.LastHitResult.Sequence ? LastHitResult : Other.LastHitResult;
        // 比如本地记到 30 对方随后发来 40 表示这一部位累计到了 40
        // 同一来源逐项取较大值 重复收到也不会再加一次
        FBBBMonsterPartDamage Combined = Parts;
        Combined.MergeMax(Other.Parts);
        FBBBMonsterStaggerContribution CombinedStagger = Stagger;
        CombinedStagger.Merge(Other.Stagger);
        const bool bTakeShock = Other.ShockEndsAt > ShockEndsAt;
        const double ShockStart = bTakeShock ? Other.ShockStartedAt : ShockStartedAt;
        const double ShockEnd = FMath::Max(ShockEndsAt, Other.ShockEndsAt);
        const double BurnEnd = FMath::Max(BurnEndsAt, Other.BurnEndsAt);
        FBBBMonsterDestructionContribution CombinedDestruction = Destruction;
        CombinedDestruction.MergeMax(Other.Destruction);
        if ((PlayerId == INDEX_NONE && !bWorldSource) || Other.LastHitTime > LastHitTime
            || (Other.LastHitTime == LastHitTime && (Other.LastHitRegion > LastHitRegion
                || (Other.LastHitRegion == LastHitRegion && Other.Parts.Exceeds(Parts)))))
        {
            *this = Other;
        }
        LastHitResult = SavedHit;
        Parts = Combined;
        Stagger = CombinedStagger;
        ShockStartedAt = ShockStart;
        ShockEndsAt = ShockEnd;
        BurnEndsAt = BurnEnd;
        Destruction = CombinedDestruction;
    }
};
