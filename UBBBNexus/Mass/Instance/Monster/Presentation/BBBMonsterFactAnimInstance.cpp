#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterFactAnimInstance.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"

#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Presentation/BBBMonsterPresentationComponent.h"
#include "GameFramework/Actor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

void UBBBMonsterFactAnimInstance::NativeInitializeAnimation()
{
    Super::NativeInitializeAnimation();

    AActor* const Owner = GetOwningActor();
    Presentation = Owner ? Owner->FindComponentByClass<UBBBMonsterPresentationComponent>() : nullptr;
    UWorld* const World = GetWorld();
    if (World && World->IsGameWorld())
    {
        ensureMsgf(Presentation.IsValid(), TEXT("[UBBBM]Fact animation requires a monster presentation component"));
    }
    TraversalActiveFact = false;
    TraversalHandAlphaFact = 0;
    MantleSequenceFact = nullptr;
    ClimbSequenceFact = nullptr;
    BehaviorFact = EBBBMonsterBehavior::Idle;
    StaggeringFact = false;
    StaggerProgressFact = 0.0f;
    StaggerVariantFact = 0;
    SpecialFact = {};
    SpecialPhaseFact = 0;
    SpecialProgressFact = 0;
    SpecialLoopPhaseFact = 0;
    CrawlingFact = false;
    CrawlProgressFact = 0.0f;
    MovementSpeedFact = 0.0f;
    ActionProgressFact = 0.0f;
    ActionElapsedFact = 0.0f;
    ActionIdFact = 0;
    StateEnteredTimeFact = 0.0f;
    ActorYawFact = GetOwningActor() ? GetOwningActor()->GetActorRotation().Yaw : 0.0f;
}

void UBBBMonsterFactAnimInstance::NativeUpdateAnimation(const float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);

    const UBBBMonsterPresentationComponent* const Source = Presentation.Get();
    // 模型可能刚刚分配给这只小怪 先等它收到第一份动画数据
    if (!Source || !Source->bHasAppliedAnimation)
    {
        return;
    }

    const auto* TraversalConfig = Source->TraversalSettings.Get();
    if (TraversalConfig)
    {
        SpecialAnimationFact = TraversalConfig->SpecialAnimation;
    }
    SpecialFact = Source->SpecialFact;
    const float SpecialElapsed = FMath::Max(0.0f, GetWorld()->GetTimeSeconds() - SpecialFact.StartedAt);
    const bool bChasing = Source->BBBMonsterBehavior == EBBBMonsterBehavior::Chase;
    const bool bEnteringFrenzy = SpecialFact.Phase == 6 && SpecialElapsed < SpecialAnimationFact.FrenzyEntrySeconds;
    // 潜行时按实际速度选动作 速度上来后继续使用普通跑步动画
    const bool bSlowStalk = SpecialFact.Phase == 5 && Source->MovementSpeed > 3.0f && Source->MovementSpeed <= 260.0f;
    const bool bSpecialLocomotion = bChasing && (bSlowStalk || bEnteringFrenzy);
    const bool bCanPlaySpecial = Source->BBBMonsterBehavior != EBBBMonsterBehavior::Dead && !Source->bCrawling
        && !Source->bStaggering && Source->TraversalFact.Kind == 0;
    const int32 PreviousSpecialPhase = SpecialPhaseFact;
    SpecialPhaseFact = bCanPlaySpecial && (SpecialFact.HoldsMovement() || bSpecialLocomotion) ? SpecialFact.Phase : 0;
    if (bCanPlaySpecial && SpecialPhaseFact == 0 && SpecialAnimationFact.bDirectionalLocomotion
        && (bChasing || Source->BBBMonsterBehavior == EBBBMonsterBehavior::Patrol) && Source->MovementSpeed > 10.0f)
    {
        const FVector Direction = GetOwningActor()->GetActorQuat().UnrotateVector(Source->MovementVelocity.GetSafeNormal2D());
        const double BackThreshold = PreviousSpecialPhase == 10 ? -.58 : -.78;
        const double SideThreshold = PreviousSpecialPhase == 8 || PreviousSpecialPhase == 9 ? .58 : .78;
        if (Direction.X < BackThreshold)
        {
            SpecialPhaseFact = 10;
        }
        else if (FMath::Abs(Direction.Y) > SideThreshold)
        {
            SpecialPhaseFact = Direction.Y < 0 ? 8 : 9;
        }
    }
    const float ClipDuration = bEnteringFrenzy ? SpecialAnimationFact.FrenzyEntrySeconds : SpecialFact.Duration;
    SpecialProgressFact = FMath::Clamp(SpecialElapsed / FMath::Max(ClipDuration, 0.01f), 0.0f, 1.0f);
    SpecialLoopPhaseFact = FMath::Frac(Source->DisplayRushDistanceCm / FMath::Max(SpecialAnimationFact.RushStride, 10.0f));
    const auto& Traversal = Source->TraversalFact;
    TraversalActiveFact = TraversalConfig && Traversal.Kind != 0
        && Source->BBBMonsterBehavior != EBBBMonsterBehavior::Dead && !Source->bCrawling;
    TraversalHighFact = Traversal.Kind == 2;
    TraversalHandAlphaFact = 0;
    if (TraversalConfig)
    {
        MantleSequenceFact = TraversalConfig->Mantle.Sequence;
        ClimbSequenceFact = TraversalConfig->Climb.Sequence;
    }
    if (TraversalActiveFact)
    {
        const float P = FMath::Clamp((GetWorld()->GetTimeSeconds() - Traversal.StartedAt)
            / FMath::Max(Traversal.Duration, 0.01f), 0.0f, 1.0f);
        MantleTimeFact = MantleSequenceFact ? P * MantleSequenceFact->GetPlayLength() : 0;
        ClimbTimeFact = ClimbSequenceFact ? P * ClimbSequenceFact->GetPlayLength() : 0;
        const auto& Clip = TraversalHighFact ? TraversalConfig->Climb : TraversalConfig->Mantle;
        const float In = FMath::Clamp((P - Clip.ContactStart) / 0.08f, 0.0f, 1.0f);
        const float Out = FMath::Clamp((Clip.ContactEnd - P) / 0.08f, 0.0f, 1.0f);
        TraversalHandAlphaFact = FMath::Min(In, Out);
        const FVector Side = GetOwningActor()->GetActorRightVector();
        auto* Mesh = GetSkelMeshComponent();
        const FTransform Component = Mesh->GetComponentTransform();
        const float LeftSign = FVector::DotProduct(Mesh->GetSocketLocation(TEXT("upperarm_l"))
            - GetOwningActor()->GetActorLocation(), Side) < 0 ? -1.0f : 1.0f;
        TraversalLeftHandFact = Component.InverseTransformPosition(Traversal.Ledge + Side * Clip.HandSpacing * 0.5f * LeftSign);
        TraversalRightHandFact = Component.InverseTransformPosition(Traversal.Ledge - Side * Clip.HandSpacing * 0.5f * LeftSign);
        TraversalLeftElbowFact = Component.InverseTransformPosition(Mesh->GetSocketLocation(TEXT("lowerarm_l")) + Side * 25.0f * LeftSign);
        TraversalRightElbowFact = Component.InverseTransformPosition(Mesh->GetSocketLocation(TEXT("lowerarm_r")) - Side * 25.0f * LeftSign);
    }
    BehaviorFact = Source->BBBMonsterBehavior;
    ActorYawFact = GetOwningActor()->GetActorRotation().Yaw;
    CrawlingFact = Source->bCrawling;
    StaggeringFact = Source->bStaggering && !TraversalActiveFact && !CrawlingFact && BehaviorFact != EBBBMonsterBehavior::Dead;
    StaggerProgressFact = Source->StaggerProgress;
    StaggerVariantFact = 0;
    switch (Source->StaggerRegion)
    {
        case EBBBMonsterHitRegion::LeftArm:
            StaggerVariantFact = 1;
            break;
        case EBBBMonsterHitRegion::RightArm:
            StaggerVariantFact = 2;
            break;
        case EBBBMonsterHitRegion::LeftLeg:
            StaggerVariantFact = 3;
            break;
        case EBBBMonsterHitRegion::RightLeg:
            StaggerVariantFact = 4;
            break;
        default:
            break;
    }
    CrawlProgressFact = Source->CrawlProgress;
    MovementSpeedFact = Source->MovementSpeed;
    VariationSeedFact = Source->VariationSeed;
    LocomotionStyleFact = Source->LocomotionStyle;
    if (bChasing && !CrawlingFact && SpecialFact.Phase == 6)
    {
        LocomotionStyleFact = 2;
    }
    AnimationSpeedFact = Source->MovementSpeed / FMath::Max(Source->AnimationSpeedScale, 0.01f);
    LoopPhaseFact = Source->LoopPhase;
    ActionProgressFact = Source->ActionProgress;
    ActionIdFact = Source->LastActionId;
    StateEnteredTimeFact = Source->StateEnteredTime;
    float Elapsed = FMath::Max(0.0f, GetWorld()->GetTimeSeconds() - StateEnteredTimeFact);
    if (BehaviorFact == EBBBMonsterBehavior::Dead && ActionProgressFact > 0.0f)
    {
        // 死亡进度已由 Mass 权威计算；当客户端时钟偏差或非模拟尸体末帧冻结时，用进度兜底驱动显式时间，防止停留在第 0 帧站姿
        const float DeathDuration = TraversalConfig
            ? FMath::Max(TraversalConfig->Animation.DeathAnimationDuration, 0.1f)
            : 5.0f;
        Elapsed = FMath::Max(Elapsed, ActionProgressFact * DeathDuration);
    }
    ActionElapsedFact = Elapsed;
    HitRegionFact = static_cast<int32>(Source->HitReaction.Region);
    HitAgeFact = Source->HitReaction.Age;
    HitDirectionFact = GetSkelMeshComponent()->GetComponentTransform().InverseTransformVectorNoScale(Source->HitReaction.Direction);
}

float UBBBMonsterFactAnimInstance::GetSpecialBlendDuration(const int32 Phase) const
{
    switch (Phase)
    {
        case 1:
            return SpecialAnimationFact.WindupBlend;
        case 2:
            return SpecialAnimationFact.RushBlend;
        case 3:
        case 7:
            return SpecialAnimationFact.RecoveryBlend;
        case 4:
            return SpecialAnimationFact.SpitBlend;
        case 6:
            return SpecialAnimationFact.RushBlend;
        default:
            return SpecialAnimationFact.NormalBlend;
    }
}
