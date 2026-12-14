#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterVariationDefinition.h"
#include "BBBMonsterPresentationDefinition.h"
#include "BBBMonsterSpecialDefinition.h"
#include "MassEntityConfigAsset.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Traits/BBBMonsterTrait.h"
#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UBBBMonsterDefinition::UBBBMonsterDefinition()
{
    Variation = CreateDefaultSubobject<UBBBMonsterVariationDefinition>(TEXT("BirthRules"));
    HitShapes = {
        {EBBBMonsterHitRegion::Torso, TEXT("pelvis"), NAME_None, {0, 0, -25}, {}, {}, 23},
        {EBBBMonsterHitRegion::Torso, TEXT("spine_01"), NAME_None, {0, 0, 0}, {}, {}, 25},
        {EBBBMonsterHitRegion::Torso, TEXT("spine_03"), NAME_None, {0, 0, 30}, {}, {}, 24},
        {EBBBMonsterHitRegion::Head, TEXT("head"), NAME_None, {0, 0, 70}, {}, {0, 0, 6}, 14},
        {EBBBMonsterHitRegion::Head, TEXT("head"), NAME_None, {0, 0, 70}, {}, {0, 0, 12}, 14},
        {EBBBMonsterHitRegion::LeftArm, TEXT("upperarm_l"), TEXT("lowerarm_l"), {0, -30, 30}, {0, -48, 10}, {}, 10},
        {EBBBMonsterHitRegion::LeftArm, TEXT("lowerarm_l"), TEXT("hand_l"), {0, -48, 10}, {0, -55, -5}, {}, 9},
        {EBBBMonsterHitRegion::RightArm, TEXT("upperarm_r"), TEXT("lowerarm_r"), {0, 30, 30}, {0, 48, 10}, {}, 10},
        {EBBBMonsterHitRegion::RightArm, TEXT("lowerarm_r"), TEXT("hand_r"), {0, 48, 10}, {0, 55, -5}, {}, 9},
        {EBBBMonsterHitRegion::LeftLeg, TEXT("thigh_l"), TEXT("calf_l"), {0, -14, -30}, {0, -14, -56}, {}, 12},
        {EBBBMonsterHitRegion::LeftLeg, TEXT("calf_l"), TEXT("foot_l"), {0, -14, -56}, {0, -14, -80}, {}, 10},
        {EBBBMonsterHitRegion::RightLeg, TEXT("thigh_r"), TEXT("calf_r"), {0, 14, -30}, {0, 14, -56}, {}, 12},
        {EBBBMonsterHitRegion::RightLeg, TEXT("calf_r"), TEXT("foot_r"), {0, 14, -56}, {0, 14, -80}, {}, 10}};
    TorsoPart = {1.0f, 0.25f, 1.0f, true};
    HeadPart = {0.35f, 0.0f, 1.0f, true};
    LeftArmPart = {0.4f, 0.5f, 0.25f, false};
    RightArmPart = LeftArmPart;
    LeftLegPart = {0.35f, 0.35f, 0.3f, false};
    RightLegPart = LeftLegPart;
    TorsoPart.RadialWeight = 0.5f;
    HeadPart.StaggerMultiplier = 1.5f;
    LeftArmPart.StaggerMultiplier = 0.75f;
    RightArmPart.StaggerMultiplier = 0.75f;
    LeftLegPart.StaggerMultiplier = 1.25f;
    RightLegPart.StaggerMultiplier = 1.25f;
    LeftArmPart.StaggerDuration = 3.0f;
    RightArmPart.StaggerDuration = 3.0f;
    LeftLegPart.StaggerDuration = 3.0f;
    RightLegPart.StaggerDuration = 3.0f;
}

const FBBBMonsterBodyPartDefinition& UBBBMonsterDefinition::GetBodyPart(const EBBBMonsterHitRegion Part) const
{
    switch (Part)
    {
        case EBBBMonsterHitRegion::Head:
            return HeadPart;
        case EBBBMonsterHitRegion::LeftArm:
            return LeftArmPart;
        case EBBBMonsterHitRegion::RightArm:
            return RightArmPart;
        case EBBBMonsterHitRegion::LeftLeg:
            return LeftLegPart;
        case EBBBMonsterHitRegion::RightLeg:
            return RightLegPart;
        default:
            return TorsoPart;
    }
}

FVector2D UBBBMonsterDefinition::ResolveAttackTiming(const uint32 Seed, const uint32 ActionId, const bool bCrawling) const
{
    const auto& Windups = bCrawling ? CrawlAttackWindup : AttackWindup;
    const auto& Recoveries = bCrawling ? CrawlAttackRecovery : AttackRecovery;
    return SelectAttackTiming(Windups, Recoveries, Seed, ActionId);
}

FVector2D UBBBMonsterDefinition::SelectAttackTiming(const TConstArrayView<float> Windups,
    const TConstArrayView<float> Recoveries, const uint32 Seed, const uint32 ActionId)
{
    // 前摇和恢复时间按下标配对 同一个种子和动作编号会选中同一对
    const int32 Choice = (static_cast<uint64>(Seed) + ActionId) % Windups.Num();
    return FVector2D(Windups[Choice], Recoveries[Choice]);
}

bool UBBBMonsterDefinition::IsValid() const
{
    const auto ValidTiming = [](const TArray<float>& Windups, const TArray<float>& Recoveries)
    {
        if (Windups.IsEmpty() || Windups.Num() != Recoveries.Num())
        {
            return false;
        }
        for (int32 Index = 0; Index < Windups.Num(); ++Index)
        {
            if (!FMath::IsFinite(Windups[Index]) || Windups[Index] <= 0.0f ||
                !FMath::IsFinite(Recoveries[Index]) || Recoveries[Index] <= 0.0f)
            {
                return false;
            }
        }
        return true;
    };
    if (!ValidTiming(AttackWindup, AttackRecovery) || !ValidTiming(CrawlAttackWindup, CrawlAttackRecovery))
    {
        return false;
    }

    float Weight = 0.f;
    for (uint8 Part = 0; Part <= 5; ++Part)
    {
        Weight += GetBodyPart(static_cast<EBBBMonsterHitRegion>(Part)).RadialWeight;
    }
    if (HitShapes.IsEmpty() || HitShapes.ContainsByPredicate([](const auto& Shape) { return !Shape.IsValid(); })
        || !FMath::IsFinite(StaggerStartValue) || StaggerStartValue < 0
        || !FMath::IsFinite(StaggerFullValue) || StaggerFullValue <= StaggerStartValue
        || !FMath::IsFinite(Weight) || Weight <= 0)
    {
        return false;
    }
    if (!Traversal.IsValid() || (Special && (Special->GetOuter() != this || !Special->IsValid())))
    {
        return false;
    }
    // 三种出生风格各自使用原动画对应的速度 阶段顺序必须完整
    for (int32 Style = 0; Style < 3; ++Style)
    {
        if (!FMath::IsFinite(PatrolSpeed[Style]) || PatrolSpeed[Style] <= 0.0
            || !FMath::IsFinite(WalkSpeed[Style]) || WalkSpeed[Style] <= 0.0
            || !FMath::IsFinite(WalkerChaseWalkSpeed[Style]) || WalkerChaseWalkSpeed[Style] <= WalkSpeed[Style]
            || !FMath::IsFinite(RunSpeed[Style]) || RunSpeed[Style] <= WalkerChaseWalkSpeed[Style]
            || !FMath::IsFinite(SprintSpeed[Style]) || SprintSpeed[Style] <= RunSpeed[Style])
        {
            return false;
        }
    }
    // 还要检查模板里的 Trait 指回当前配置 防止选中了另一种小怪的模板
    const auto* Trait = EntityConfig ? Cast<UBBBMonsterTrait>(EntityConfig->FindTrait(UBBBMonsterTrait::StaticClass())) : nullptr;
    return EntityConfig != nullptr
        && Trait && Trait->Definition == this
        && Variation != nullptr && Variation->IsValid()
        && FMath::IsFinite(MaxHealth) && MaxHealth > 0.0f
        && TorsoPart.IsValid() && HeadPart.IsValid() && LeftArmPart.IsValid() && RightArmPart.IsValid()
        && LeftLegPart.IsValid() && RightLegPart.IsValid()
        && FMath::IsFinite(OneArmAttackRatio) && OneArmAttackRatio >= 0.0f && OneArmAttackRatio <= 1.0f
        && FMath::IsFinite(WalkTurnRate) && WalkTurnRate > 0.0f
        && FMath::IsFinite(RunTurnRate) && RunTurnRate > 0.0f
        && FMath::IsFinite(CrawlTurnRate) && CrawlTurnRate > 0.0f
        && FMath::IsFinite(CorpseLifetime) && CorpseLifetime >= 5.0f
        && FMath::IsFinite(WalkerRunDistanceMin) && WalkerRunDistanceMin > 0.0f
        && FMath::IsFinite(WalkerRunDistanceMax) && WalkerRunDistanceMax >= WalkerRunDistanceMin
        && FMath::IsFinite(Acceleration) && Acceleration > 0.0f
        && FMath::IsFinite(Deceleration) && Deceleration > 0.0f
        && FMath::IsFinite(SprintDistance) && SprintDistance > 0.0f
        && FMath::IsFinite(BodyHitSpeedRatio) && BodyHitSpeedRatio >= 0.1f && BodyHitSpeedRatio <= 1.0f
        && FMath::IsFinite(ArmHitSpeedRatio) && ArmHitSpeedRatio >= 0.1f && ArmHitSpeedRatio <= 1.0f
        && FMath::IsFinite(LegHitSpeedRatio) && LegHitSpeedRatio >= 0.1f && LegHitSpeedRatio <= 1.0f
        && FMath::IsFinite(BodyHitSlowDuration) && BodyHitSlowDuration > 0.0f
        && FMath::IsFinite(ArmHitSlowDuration) && ArmHitSlowDuration > 0.0f
        && FMath::IsFinite(LegHitSlowDuration) && LegHitSlowDuration > 0.0f
        && FMath::IsFinite(HitSlowHoldDuration) && HitSlowHoldDuration >= 0.0f
        && FMath::IsFinite(HitStopDuration) && HitStopDuration >= 0.0f && HitStopDuration <= 0.2f
        && FMath::IsFinite(CrawlSpeed) && CrawlSpeed > 0.0f && CrawlSpeed <= RunSpeed.GetMin()
        && FMath::IsFinite(CrawlCapsuleHalfHeight) && CrawlCapsuleHalfHeight >= CollisionRadius && CrawlCapsuleHalfHeight <= CapsuleHalfHeight
        && FMath::IsFinite(CrawlTransitionDuration) && CrawlTransitionDuration > 0.0f
        && FMath::IsFinite(CrawlMaxStepHeight) && CrawlMaxStepHeight >= 0.0f && CrawlMaxStepHeight < CrawlCapsuleHalfHeight
        && FMath::IsFinite(IdleDurationMin) && IdleDurationMin > 0.0f
        && FMath::IsFinite(IdleDurationMax) && IdleDurationMax >= IdleDurationMin
        && FMath::IsFinite(PatrolDurationMin) && PatrolDurationMin > 0.0f
        && FMath::IsFinite(PatrolDurationMax) && PatrolDurationMax >= PatrolDurationMin
        && FMath::IsFinite(AlertDuration) && AlertDuration > 0.0f
        && FMath::IsFinite(SightRange) && SightRange >= 0.0f
        && FMath::IsFinite(SightAngle) && SightAngle > 0.0f && SightAngle <= 180.0f
        && FMath::IsFinite(SightConfirmMin) && SightConfirmMin > 0.0f
        && FMath::IsFinite(SightConfirmMax) && SightConfirmMax >= SightConfirmMin
        && FMath::IsFinite(AwarenessDecayDuration) && AwarenessDecayDuration > 0.0f
        && FMath::IsFinite(TargetMemoryDuration) && TargetMemoryDuration > 0.0f
        && FMath::IsFinite(TargetLeashDistance) && TargetLeashDistance >= SightRange
        && FMath::IsFinite(TargetSwitchRatio) && TargetSwitchRatio > 0.0f && TargetSwitchRatio < 1.0f
        && FMath::IsFinite(TargetSwitchAdvantage) && TargetSwitchAdvantage >= 0.0f
        && FMath::IsFinite(TargetSwitchDuration) && TargetSwitchDuration >= 0.0f
        && FMath::IsFinite(AllyAlertRange) && AllyAlertRange >= 0.0f
        && FMath::IsFinite(AllyAlertCooldown) && AllyAlertCooldown > 0.0f
        && FMath::IsFinite(InvestigationAlertDuration) && InvestigationAlertDuration > 0.0f
        && FMath::IsFinite(NavigationNearInterval) && NavigationNearInterval >= 0.1f
        && FMath::IsFinite(NavigationFarInterval) && NavigationFarInterval >= NavigationNearInterval
        && FMath::IsFinite(NavigationFarDistance) && NavigationFarDistance > 0.0f
        && FMath::IsFinite(NavigationNearGoalThreshold) && NavigationNearGoalThreshold > 0.0f
        && FMath::IsFinite(NavigationFarGoalThreshold) && NavigationFarGoalThreshold >= NavigationNearGoalThreshold
        && FMath::IsFinite(NavigationMaxPathAge) && NavigationMaxPathAge >= NavigationFarInterval
        && FMath::IsFinite(NavigationStuckDuration) && NavigationStuckDuration > 0.0f
        && FMath::IsFinite(NavigationRetryDuration) && NavigationRetryDuration > 0.0f
        && FMath::IsFinite(NavigationFollowInterval) && NavigationFollowInterval >= 0.05f && NavigationFollowInterval <= 0.5f
        && FMath::IsFinite(NavigationCurveAngle) && NavigationCurveAngle >= 0.0f && NavigationCurveAngle <= 35.0f
        && FMath::IsFinite(NavigationCurvePeriod) && NavigationCurvePeriod >= 1.0f && NavigationCurvePeriod <= 30.0f
        && FMath::IsFinite(NavigationCurveRunScale) && NavigationCurveRunScale >= 0.0f && NavigationCurveRunScale <= 1.0f
        && FMath::IsFinite(NavigationCurveFadeDistance) && NavigationCurveFadeDistance >= 1.0f && NavigationCurveFadeDistance <= 3000.0f
        && FMath::IsFinite(UnsupportedLifetime) && UnsupportedLifetime >= 5.0f && UnsupportedLifetime <= 120.0f
        && FMath::IsFinite(ApproachRange) && ApproachRange >= 200
        && FMath::IsFinite(ApproachSpread) && ApproachSpread >= 0 && ApproachSpread <= 150
        && NavigationFailureLimit >= 1 && NavigationFailureLimit <= 10
        && FMath::IsFinite(CollisionRadius) && CollisionRadius > 0.0f
        && FMath::IsFinite(CapsuleHalfHeight) && CapsuleHalfHeight >= CollisionRadius
        && FMath::IsFinite(MaxStepHeight) && MaxStepHeight >= 0.0f && MaxStepHeight < CapsuleHalfHeight
        && FMath::IsFinite(MaxWalkableSlopeAngle) && MaxWalkableSlopeAngle >= 0.0f && MaxWalkableSlopeAngle <= 80.0f
        && FMath::IsFinite(NeighborSearchRadius) && NeighborSearchRadius >= CollisionRadius * 2
        && FMath::IsFinite(AvoidanceWeight) && AvoidanceWeight >= 0.0f
        && FMath::IsFinite(AttackRange) && AttackRange > 0.0f
        && FMath::IsFinite(AttackDamage) && AttackDamage >= 0.0f
        && FMath::IsFinite(AttackCooldown) && AttackCooldown >= 0.0f
        && FMath::IsFinite(AttackCooldownVariation) && AttackCooldownVariation >= 0.0f && AttackCooldownVariation <= 0.3f;
}

#if WITH_EDITOR
EDataValidationResult UBBBMonsterDefinition::IsDataValid(FDataValidationContext& Context) const
{
    if (!IsValid())
    {
        Context.AddError(FText::FromString(TEXT("僵尸逻辑参数无效 或实体模板没有通过僵尸 Trait 指回本配置")));
        return EDataValidationResult::Invalid;
    }
    if (!Presentation || !Presentation->IsValid()
        || (WalkSpeed - Presentation->Animation.SlowWalkSampleSpeed).GetMin() <= 0.0
        || Presentation->Animation.DeathAnimationDuration >= CorpseLifetime
        || Presentation->Animation.CorpseSimulationDuration >= CorpseLifetime)
    {
        Context.AddError(FText::FromString(TEXT("表现配置缺失 或移动采样与尸体时序不匹配")));
        return EDataValidationResult::Invalid;
    }
    return EDataValidationResult::Valid;
}
#endif
