#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Traits/BBBMonsterTrait.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/HitReaction/BBBMonsterHitReactionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterTraversalFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"

#include "MassEntityTemplateRegistry.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterSpawnOwnershipFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterGroundFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMobilityFragment.h"
#include "MassActorSubsystem.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterGoreFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Network/BBBMonsterNetworkInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehavior.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterHealthFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterAuraFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Behavior/BBBMonsterBehaviorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterMovementFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterNavigationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterPerceptionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterAvoidanceFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterCombatFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterPresentationStateFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Presentation/BBBMonsterPresentationSmoothingFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterTargetFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Health/BBBMonsterDeathFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Perception/BBBMonsterPerceptionInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Spawn/BBBMonsterVariationFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterInitializationPendingTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSpecialDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Combat/BBBMonsterSpecialFragment.h"

void UBBBMonsterTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
    const UBBBMonsterDefinition* Settings = Definition;
    if (BuildContext.IsInspectingData())
    {
        Settings = GetDefault<UBBBMonsterDefinition>();
    }

    if (!ensureMsgf(Settings != nullptr && (BuildContext.IsInspectingData() || Settings->IsValid()), TEXT("Mass 小怪配置不完整 %s"), *GetPathNameSafe(Settings)))
    {
        return;
    }
    if (!BuildContext.IsInspectingData() && !ensureMsgf(Settings->Presentation && Settings->Presentation->IsValid()
        && (Settings->WalkSpeed - Settings->Presentation->Animation.SlowWalkSampleSpeed).GetMin() > 0.0
        && Settings->Presentation->Animation.DeathAnimationDuration < Settings->CorpseLifetime
        && Settings->Presentation->Animation.CorpseSimulationDuration < Settings->CorpseLifetime,
        TEXT("Mass 小怪表现配置不完整或与逻辑时序不匹配 %s"), *GetPathNameSafe(Settings)))
    {
        return;
    }

    // 普通和特殊小怪共用小怪标记 只有配置了特殊行为才额外分配对应的 Fragment
    BuildContext.AddTag<FBBBMonsterTag>();
    if (Settings->Special && Settings->Special->Kind != EBBBMonsterSpecialKind::None)
    {
        BuildContext.AddFragment<FBBBMonsterSpecialFragment>();
    }
    // 新实体先带着这个标记 个体属性填好后由 InitializationProcessor 移除
    BuildContext.AddTag<FBBBMonsterInitializationPendingTag>();
    BuildContext.AddFragment<FBBBMonsterVariationFragment>();
    BuildContext.AddFragment<FBBBMonsterSpawnOwnershipFragment>();
    BuildContext.AddTag<FMassCustomMovementTag>();
    // 位置和速度各是一列 处理器可以只取自己要读写的那几列
    BuildContext.AddFragment<FTransformFragment>();
    BuildContext.AddFragment<FMassVelocityFragment>();
    BuildContext.AddFragment<FBBBMonsterGroundFragment>();
    BuildContext.AddFragment<FBBBMonsterTraversalFragment>();
    BuildContext.AddFragment<FBBBMonsterMobilityFragment>();
    BuildContext.AddFragment<FBBBMonsterAuraFragment>();
    BuildContext.AddFragment<FMassActorFragment>();
    BuildContext.AddFragment<FBBBMonsterHealthInputFragment>();
    BuildContext.AddFragment<FBBBMonsterNetworkInputFragment>();
    BuildContext.AddFragment<FBBBMonsterDamageFragment>();
    BuildContext.AddFragment<FBBBMonsterHitReactionFragment>();
    BuildContext.AddFragment<FBBBMonsterDeathFragment>();
    auto& Behavior = BuildContext.AddFragment_GetRef<FBBBMonsterBehaviorFragment>();
    Behavior.IdleDurationMin = Settings->IdleDurationMin;
    Behavior.IdleDurationMax = Settings->IdleDurationMax;
    Behavior.PatrolDurationMin = Settings->PatrolDurationMin;
    Behavior.PatrolDurationMax = Settings->PatrolDurationMax;
    Behavior.AlertDuration = Settings->AlertDuration;
    BuildContext.AddFragment<FBBBMonsterNavigationFragment>();
    BuildContext.AddFragment<FBBBMonsterTargetFragment>();
    BuildContext.AddFragment<FBBBMonsterPerceptionInputFragment>();
    BuildContext.AddFragment<FBBBMonsterStimulusFragment>();
    BuildContext.AddFragment<FBBBMonsterPresentationStateFragment>();
    BuildContext.AddFragment<FBBBMonsterPresentationSmoothingFragment>();
    BuildContext.AddFragment<FBBBMonsterGoreFragment>();

    // 同类小怪引用同一份配置 当前生命和速度则由各自的 Fragment 保存
    auto& Network = BuildContext.AddFragment_GetRef<FBBBMonsterNetworkFragment>();
    Network.Definition = Definition;
    auto& Health = BuildContext.AddFragment_GetRef<FBBBMonsterHealthFragment>();
    Health.CurrentHealth = Settings->MaxHealth;
    Health.MainHealth = Settings->MaxHealth;
    Health.MaxHealth = Settings->MaxHealth;
    Health.CorpseLifetime = Settings->CorpseLifetime;
    auto& Movement = BuildContext.AddFragment_GetRef<FBBBMonsterMovementFragment>();
    Movement.PatrolSpeed = Settings->PatrolSpeed[0];
    Movement.WalkSpeed = Settings->WalkSpeed[0];
    Movement.WalkerChaseWalkSpeed = Settings->WalkerChaseWalkSpeed[0];
    Movement.RunSpeed = Settings->RunSpeed[0];
    Movement.SprintSpeed = Settings->SprintSpeed[0];
    Movement.Acceleration = Settings->Acceleration;
    Movement.Deceleration = Settings->Deceleration;
    Movement.SprintDistance = Settings->SprintDistance;
    Movement.CapsuleRadius = Settings->CollisionRadius;
    Movement.CapsuleHalfHeight = Settings->CapsuleHalfHeight;
    Movement.MaxStepHeight = Settings->MaxStepHeight;
    Movement.WalkableFloorZ = FMath::Cos(FMath::DegreesToRadians(Settings->MaxWalkableSlopeAngle));
    auto& Perception = BuildContext.AddFragment_GetRef<FBBBMonsterPerceptionFragment>();
    Perception.SightRange = Settings->SightRange;
    auto& Avoidance = BuildContext.AddFragment_GetRef<FBBBMonsterAvoidanceFragment>();
    Avoidance.CollisionRadius = Settings->CollisionRadius;
    Avoidance.NeighborSearchRadius = Settings->NeighborSearchRadius;
    Avoidance.AvoidanceWeight = Settings->AvoidanceWeight;
    auto& Combat = BuildContext.AddFragment_GetRef<FBBBMonsterCombatFragment>();
    Combat.AttackRange = Settings->AttackRange;
    Combat.AttackDamage = Settings->AttackDamage;
    Combat.AttackCooldown = Settings->AttackCooldown;
    Combat.AttackWindup = Settings->AttackWindup[0];
    Combat.AttackRecovery = Settings->AttackRecovery[0];
}
