#include "BBBMonsterTruckCombatSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"

void UBBBMonsterTruckCombatSubsystem::SetAttackTarget(AActor* Truck)
{
    if (GetWorld()->GetNetMode() != NM_Client && (!Truck || Truck->GetWorld() == GetWorld()))
    {
        AttackTarget = Truck;
    }
}

AActor* UBBBMonsterTruckCombatSubsystem::GetAttackTarget() const
{
    AActor* Truck = AttackTarget.Get();
    return Truck && Truck->CanBeDamaged() ? Truck : nullptr;
}

const AActor* UBBBMonsterTruckCombatSubsystem::GetAdvancingTruck(const double WorldTime) const
{
    constexpr double MovementGraceSeconds = 0.2;
    return WorldTime - LastForwardTravelTime <= MovementGraceSeconds ? RamSource.Get() : nullptr;
}

void UBBBMonsterTruckCombatSubsystem::RamMonsters(AActor& Truck, const FTransform& OldTransform, const FTransform& NewTransform)
{
    if (!Truck.HasAuthority() || Truck.GetWorld() != GetWorld() || GetWorld()->GetNetMode() == NM_Client)
    {
        return;
    }
    const FVector Delta = NewTransform.GetLocation() - OldTransform.GetLocation();
    const FVector Forward = NewTransform.GetUnitAxis(EAxis::X).GetSafeNormal2D();
    const float DeltaSeconds = GetWorld()->GetDeltaSeconds();
    if (!Delta.ContainsNaN() && Delta.SizeSquared() <= FMath::Square(350.0)
        && DeltaSeconds > UE_SMALL_NUMBER && FVector::DotProduct(Delta, Forward) > DeltaSeconds * 100.0f)
    {
        if (RamSource.Get() != &Truck)
        {
            RamSource = &Truck;
            RammedEntities.Reset();
        }
        LastForwardTravelTime = GetWorld()->GetTimeSeconds();
        const FVector Bumper(438.0, 0.0, 87.0);
        PendingSweep.Emplace(FRamSweep{OldTransform.TransformPosition(Bumper), NewTransform.TransformPosition(Bumper),
            Forward, static_cast<float>(FVector::DotProduct(Delta, Forward) / DeltaSeconds), FGuid::NewGuid(), &Truck});
    }
}

TOptional<UBBBMonsterTruckCombatSubsystem::FRamSweep> UBBBMonsterTruckCombatSubsystem::ConsumeRamSweep()
{
    // 取走这次移动记录后立即清空 同一段位移不能重复处理
    TOptional<FRamSweep> Sweep = MoveTemp(PendingSweep);
    PendingSweep.Reset();
    return Sweep;
}

bool UBBBMonsterTruckCombatSubsystem::CanRam(FMassEntityHandle Entity, bool bLethal, float Time) const
{
    const float* NextImpactAt = RammedEntities.Find(Entity);
    return !NextImpactAt || (*NextImpactAt < MAX_flt && (bLethal || Time >= *NextImpactAt));
}

void UBBBMonsterTruckCombatSubsystem::MarkRammed(FMassEntityHandle Entity, bool bLethal, float Time)
{
    RammedEntities.Add(Entity, bLethal ? MAX_flt : Time + 0.55f);
}
