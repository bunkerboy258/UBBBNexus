#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Traits/BBBProjectileTrait.h"

#include "MassEntityTemplateRegistry.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Tags/BBBProjectileTag.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Spawn/BBBProjectileSpawnInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Movement/BBBProjectileMotionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Collision/BBBProjectileCollisionFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Lifetime/BBBProjectileLifetimeFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Projectile/Fragments/Presentation/BBBProjectilePresentationFragment.h"

void UBBBProjectileTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
    // 实体只保存位置和各阶段要用的数据 模型由单独的表现系统成批更新
    BuildContext.AddTag<FBBBProjectileTag>();
    BuildContext.AddTag<FMassCustomMovementTag>();
    BuildContext.AddFragment<FTransformFragment>();
    BuildContext.AddFragment<FMassVelocityFragment>();
    BuildContext.AddFragment<FBBBProjectileSpawnInputFragment>();
    BuildContext.AddFragment<FBBBProjectileMotionFragment>();
    BuildContext.AddFragment<FBBBProjectileCollisionFragment>();
    BuildContext.AddFragment<FBBBProjectileLifetimeFragment>();
    BuildContext.AddFragment<FBBBProjectilePresentationFragment>();
}
