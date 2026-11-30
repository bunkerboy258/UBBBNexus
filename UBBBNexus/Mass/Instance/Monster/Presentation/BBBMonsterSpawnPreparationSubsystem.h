#pragma once
#include "Subsystems/WorldSubsystem.h"
#include "BBBMonsterSpawnPreparationSubsystem.generated.h"

class UBBBMonsterDefinition;

/** 当前关卡使用的僵尸模板及基础表现准备 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterSpawnPreparationSubsystem final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    /** 开场资源已可用 */
    FSimpleMulticastDelegate OnReady;

    /**
     * @param Definitions	地图烘焙的小怪定义
     * @return 当前清单是否可以进入准备
     */
    bool BeginPreparation(const TArray<TObjectPtr<UBBBMonsterDefinition>>& Definitions);

    /**
     * @param Definition	本次生成使用的小怪定义
     * @return 当前关卡是否允许该定义
     */
    bool Allows(const UBBBMonsterDefinition& Definition) const;

    /** @return 已登记关卡是否仍在等待或失败 */
    bool IsBlocking() const { return bRequested && !bReady; }

    /** @return 使当前关卡停止刷怪的原因 */
    const FString& GetFailure() const { return Failure; }

    virtual void Tick(float DeltaSeconds) override;
    virtual bool IsTickable() const override;
    virtual TStatId GetStatId() const override;

private:
    /** 关卡运行期间唯一允许的静态类型集合 */
    UPROPERTY()
    TArray<TObjectPtr<UBBBMonsterDefinition>> Types;

    /** 下一种待准备的配置下标 */
    int32 NextType = 0;

    /** 开始准备时的真实时间 */
    double RequestedAt = 0.0;

    /** 当前关卡提供了烘焙清单 */
    bool bRequested = false;

    /** 允许本关创建玩法实体 */
    bool bReady = false;

    /** 资源准备失败信息 */
    FString Failure;

    void Reject(const FString& Reason);
};
