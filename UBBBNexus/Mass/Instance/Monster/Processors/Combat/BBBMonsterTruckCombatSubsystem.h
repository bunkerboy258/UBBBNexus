#pragma once

#include "CoreMinimal.h"
#include "Mass/EntityHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "BBBMonsterTruckCombatSubsystem.generated.h"

/** 房主世界中的任务卡车目标与本帧已成立的车头运动。 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterTruckCombatSubsystem final : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    struct FRamSweep
    {
        FVector Start;
        FVector End;
        FVector Direction;
        float Speed;
        FGuid AttackId;
        TWeakObjectPtr<AActor> Truck;
    };

    /** 登记可被僵尸攻击的卡车，空值停止索敌。 */
    void SetAttackTarget(AActor* Truck);
    AActor* GetAttackTarget() const;

    /** 读取最近持续前进的任务卡车 */
    const AActor* GetAdvancingTruck(double WorldTime) const;

    /** 提交本帧实际车头位移，供僵尸攻击处理器在房主处理。 */
    void RamMonsters(AActor& Truck, const FTransform& OldTransform, const FTransform& NewTransform);
    TOptional<FRamSweep> ConsumeRamSweep();
    bool CanRam(FMassEntityHandle Entity, bool bLethal, float Time) const;
    void MarkRammed(FMassEntityHandle Entity, bool bLethal, float Time);

private:
    TWeakObjectPtr<AActor> AttackTarget;
    TWeakObjectPtr<AActor> RamSource;
    double LastForwardTravelTime = -1.0;
    TOptional<FRamSweep> PendingSweep;
    TMap<FMassEntityHandle, float> RammedEntities;
};
