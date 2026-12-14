#pragma once

#include "Engine/DataAsset.h"
#include "BBBMonsterBodyPartDefinition.h"
#include "BBBMonsterTargetAcquisitionMode.h"
#include "BBBMonsterTraversalSettings.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/HitReaction/BBBMonsterHitRegion.h"
#include "BBBMonsterHitShapeDefinition.h"
#include "BBBMonsterDefinition.generated.h"

class UMassEntityConfigAsset;
class UBBBMonsterVariationDefinition;
class UBBBMonsterPresentationDefinition;
class UBBBMonsterSpecialDefinition;
class USkeletalMesh;
class UMaterialInterface;

/** 同一种小怪共用这份配置 模板决定出生时带哪些数据 当前生命和动作各自保存 */
UCLASS(BlueprintType, meta = (DisplayName = "僵尸逻辑配置"))
class ABBB_EVAC_API UBBBMonsterDefinition final : public UDataAsset
{
    GENERATED_BODY()

public:
    /** 特感专用能力 普通僵尸保持为空 */
    UPROPERTY(EditAnywhere, Instanced, Category = "特殊感染者", meta = (DisplayName = "特殊能力"))
    TObjectPtr<UBBBMonsterSpecialDefinition> Special;

    UPROPERTY(EditAnywhere, Category = "攀爬", meta = (DisplayName = "上台与攀爬"))
    FBBBMonsterTraversalSettings Traversal;

    /** 模型 动画和受伤效果从这里取 生命与行动由处理器计算 */
    UPROPERTY(EditAnywhere, Category = "表现配置", meta = (DisplayName = "表现配置"))
    TObjectPtr<UBBBMonsterPresentationDefinition> Presentation;

    /** @return 建立六个部位的默认静态规则 */
    UBBBMonsterDefinition();

    /** 本目标的部位命中形状 身体可用时跟随实际骨骼 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "伤害与部位", meta = (DisplayName = "命中形状"))
    TArray<FBBBMonsterHitShapeDefinition> HitShapes;

    /** 有效踉跄强度不超过此值时不触发 */
    UPROPERTY(EditAnywhere, Category = "伤害与部位", meta = (DisplayName = "踉跄起始强度", ClampMin = "0"))
    float StaggerStartValue = 0.f;

    /** 有效踉跄强度达到此值时必定触发 */
    UPROPERTY(EditAnywhere, Category = "伤害与部位", meta = (DisplayName = "踉跄满额强度", ClampMin = "0.1"))
    float StaggerFullValue = 100.f;

    /** 躯干生命与耐久规则 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "伤害与部位", meta = (DisplayName = "躯干"))
    FBBBMonsterBodyPartDefinition TorsoPart;

    /** 头部生命与耐久规则 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "伤害与部位", meta = (DisplayName = "头部"))
    FBBBMonsterBodyPartDefinition HeadPart;

    /** 左臂生命与耐久规则 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "伤害与部位", meta = (DisplayName = "左臂"))
    FBBBMonsterBodyPartDefinition LeftArmPart;

    /** 右臂生命与耐久规则 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "伤害与部位", meta = (DisplayName = "右臂"))
    FBBBMonsterBodyPartDefinition RightArmPart;

    /** 左腿生命与耐久规则 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "伤害与部位", meta = (DisplayName = "左腿"))
    FBBBMonsterBodyPartDefinition LeftLegPart;

    /** 右腿生命与耐久规则 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "伤害与部位", meta = (DisplayName = "右腿"))
    FBBBMonsterBodyPartDefinition RightLegPart;

    /**
     * @param Part	部位编号
     * @return 对应部位静态规则
     */
    const FBBBMonsterBodyPartDefinition& GetBodyPart(EBBBMonsterHitRegion Part) const;

    /** 单臂损毁后保留的攻击伤害比例 */
    UPROPERTY(EditAnywhere, Category = "伤害与部位", meta = (ClampMin = "0.0", ClampMax = "1.0", DisplayName = "单臂攻击比例"))
    float OneArmAttackRatio = 0.55f;

    /** 行走朝向每秒最大变化角度 */
    UPROPERTY(EditAnywhere, Category = "移动与地面", meta = (ClampMin = "1.0", DisplayName = "走尸转向速度"))
    float WalkTurnRate = 140.0f;

    /** 奔跑朝向每秒最大变化角度 */
    UPROPERTY(EditAnywhere, Category = "移动与地面", meta = (ClampMin = "1.0", DisplayName = "跑尸转向速度"))
    float RunTurnRate = 260.0f;

    /** 爬行朝向每秒最大变化角度 */
    UPROPERTY(EditAnywhere, Category = "移动与地面", meta = (ClampMin = "1.0", DisplayName = "爬行转向速度"))
    float CrawlTurnRate = 90.0f;
    /** 还原出生时使用的实体模板 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "模板", meta = (DisplayName = "实体配置"))
    TObjectPtr<UMassEntityConfigAsset> EntityConfig;

    /** 全部外观共享的出生个体化规则 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "出生差异", meta = (DisplayName = "出生差异"))
    TObjectPtr<UBBBMonsterVariationDefinition> Variation;

    /** 最大生命值 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "生命", meta = (ClampMin = "0.0", DisplayName = "最大生命值"))
    float MaxHealth = 100.0f;

    /** 死亡表现保留秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "死亡与回收", meta = (ClampMin = "5.0", DisplayName = "尸体保留时长"))
    float CorpseLifetime = 20.0f;

    /** 游荡速度按巡逻动画的原始步幅与节奏配置 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "1.0", Units = "cm/s", DisplayName = "游荡速度"))
    FVector PatrolSpeed = FVector(35.0f);

    /** 追击步态的基础行走采样速度 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "1.0", DisplayName = "走路速度"))
    FVector WalkSpeed = FVector(100.0f);

    /** 走尸追击尚未转跑时的行走速度 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "1.0", Units = "cm/s", DisplayName = "走尸追击行走速度"))
    FVector WalkerChaseWalkSpeed = FVector(180.0f);

    /** 每只走尸出生时抽取转跑距离的下界 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "1.0", Units = "cm", DisplayName = "走尸转跑距离下界"))
    float WalkerRunDistanceMin = 1400.0f;

    /** 每只走尸出生时抽取转跑距离的上界 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "1.0", Units = "cm", DisplayName = "走尸转跑距离上界"))
    float WalkerRunDistanceMax = 2200.0f;

    /** 中距离追击速度 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "1.0", DisplayName = "跑步速度"))
    FVector RunSpeed = FVector(300.0f);

    /** 远距离追击速度 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "1.0", DisplayName = "冲刺速度"))
    FVector SprintSpeed = FVector(500.0f);

    /** 正常移动加速度 厘米每平方秒 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "1.0", DisplayName = "加速度"))
    float Acceleration = 600.0f;

    /** 正常移动减速度 厘米每平方秒 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "1.0", DisplayName = "减速度"))
    float Deceleration = 900.0f;

    /** 剩余接近距离进入冲刺的阈值 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "1.0", DisplayName = "冲刺距离阈值"))
    float SprintDistance = 900.0f;

    /** 头部与躯干有效命中的最低速度比例 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "受击行动影响", meta = (ClampMin = "0.1", ClampMax = "1.0", DisplayName = "躯干受击速度比例"))
    float BodyHitSpeedRatio = 0.25f;

    /** 头部与躯干减速的平滑恢复秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "受击行动影响", meta = (ClampMin = "0.01", Units = "s", DisplayName = "躯干减速恢复时间"))
    float BodyHitSlowDuration = 0.6f;

    /** 手臂有效命中的最低速度比例 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "受击行动影响", meta = (ClampMin = "0.1", ClampMax = "1.0", DisplayName = "手臂受击速度比例"))
    float ArmHitSpeedRatio = 0.5f;

    /** 手臂减速的平滑恢复秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "受击行动影响", meta = (ClampMin = "0.01", Units = "s", DisplayName = "手臂减速恢复时间"))
    float ArmHitSlowDuration = 0.5f;

    /** 腿部有效命中的最低速度比例 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "受击行动影响", meta = (ClampMin = "0.1", ClampMax = "1.0", DisplayName = "腿部受击速度比例"))
    float LegHitSpeedRatio = 0.15f;

    /** 腿部减速的平滑恢复秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "受击行动影响", meta = (ClampMin = "0.01", Units = "s", DisplayName = "腿部减速恢复时间"))
    float LegHitSlowDuration = 0.7f;

    /** 命中后保持最低速度的秒数 连射刷新保持阶段 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "受击行动影响", meta = (ClampMin = "0.0", Units = "s", DisplayName = "受击减速保持时间"))
    float HitSlowHoldDuration = 0.3f;

    /** 轻受击水平停顿秒数 不影响落地和重力 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "受击行动影响", meta = (ClampMin = "0.0", ClampMax = "0.2", Units = "s", DisplayName = "受击停顿时间"))
    float HitStopDuration = 0.1f;

    /** 爬行的水平移动速度 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "爬行", meta = (ClampMin = "1.0", Units = "cm/s", DisplayName = "爬行速度"))
    float CrawlSpeed = 75.0f;

    /** 爬行逻辑胶囊半高 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "爬行", meta = (ClampMin = "1.0", Units = "cm", DisplayName = "爬行胶囊半高"))
    float CrawlCapsuleHalfHeight = 45.0f;

    /** 腿部失去支撑到完成爬行姿势的秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "爬行", meta = (ClampMin = "0.01", Units = "s", DisplayName = "转入爬行时间"))
    float CrawlTransitionDuration = 1.0f;

    /** 爬行时允许跨越的台阶高度 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "爬行", meta = (ClampMin = "0.0", Units = "cm", DisplayName = "爬行台阶高度"))
    float CrawlMaxStepHeight = 10.0f;

    /** 随机待机时长的下界 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "巡逻与警觉", meta = (ClampMin = "0.1", DisplayName = "最短待机时间"))
    float IdleDurationMin = 2.0f;

    /** 随机待机时长的上界 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "巡逻与警觉", meta = (ClampMin = "0.1", DisplayName = "最长待机时间"))
    float IdleDurationMax = 4.0f;

    /** 随机巡逻时长的下界 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "巡逻与警觉", meta = (ClampMin = "0.1", DisplayName = "最短巡逻时间"))
    float PatrolDurationMin = 2.0f;

    /** 随机巡逻时长的上界 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "巡逻与警觉", meta = (ClampMin = "0.1", DisplayName = "最长巡逻时间"))
    float PatrolDurationMax = 5.0f;

    /** 发现或丢失目标后的警觉停留时间 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "巡逻与警觉", meta = (ClampMin = "0.1", DisplayName = "警觉时间"))
    float AlertDuration = 0.35f;

    /** 决定没有目标时允许使用哪些索敌线索 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (DisplayName = "索敌模式"))
    EBBBMonsterTargetAcquisitionMode TargetAcquisitionMode = EBBBMonsterTargetAcquisitionMode::ActivePerception;

    /** 感知范围 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "0.0", DisplayName = "视野范围"))
    float SightRange = 4500.0f;

    /** 初次发现的前方视野总夹角 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "1.0", ClampMax = "180.0", DisplayName = "视觉夹角"))
    float SightAngle = 160.0f;

    /** 近距离完整暴露的发现秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "0.1", DisplayName = "最快视觉确认时间"))
    float SightConfirmMin = 0.12f;

    /** 远距离或部分暴露的发现秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "0.1", DisplayName = "最慢视觉确认时间"))
    float SightConfirmMax = 0.45f;

    /** 未确认警觉完全消退所需秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "0.1", DisplayName = "警觉消退时间"))
    float AwarenessDecayDuration = 1.5f;

    /** 无新视觉确认时的追踪上限秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "0.1", DisplayName = "失去感知追踪时间"))
    float TargetMemoryDuration = 12.0f;

    /** 最后确认位置超过此距离停止追踪 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "1.0", DisplayName = "最大追踪距离"))
    float TargetLeashDistance = 7500.0f;

    /** 新目标相对于当前目标必须达到的距离比例 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "0.1", ClampMax = "0.99", DisplayName = "切换目标距离比例"))
    float TargetSwitchRatio = 0.8f;

    /** 新目标还必须具有的绝对距离优势 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "0.0", DisplayName = "切换目标距离优势"))
    float TargetSwitchAdvantage = 100.0f;

    /** 新候选持续占优后才切换 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "0.0", DisplayName = "切换目标确认时间"))
    float TargetSwitchDuration = 0.3f;

    /** 自己视觉确认后向同伴示警的距离 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "0.0", DisplayName = "同伴示警范围"))
    float AllyAlertRange = 1200.0f;

    /** 两次同伴示警之间的最短秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "0.1", DisplayName = "同伴示警间隔"))
    float AllyAlertCooldown = 3.0f;

    /** 到达最后线索位置后的停留秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "感知与索敌", meta = (ClampMin = "0.1", DisplayName = "调查结束警觉时间"))
    float InvestigationAlertDuration = 1.5f;

    /** 目标明显移动后 近距离重算的最短间隔 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路", meta = (DisplayName = "近距离重算间隔", Units = "s", ClampMin = "0.1"))
    float NavigationNearInterval = 0.4f;

    /** 远处的怪物降低重算频率 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路", meta = (DisplayName = "远距离重算间隔", Units = "s", ClampMin = "0.1"))
    float NavigationFarInterval = 1.2f;

    /** 超过此距离降低完整寻路刷新频率 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路", meta = (DisplayName = "远距离分界", Units = "cm", ClampMin = "1"))
    float NavigationFarDistance = 3000.0f;

    /** 近处目标自上次查询移动此距离后才请求重算 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路", meta = (DisplayName = "近距离目标移动阈值", Units = "cm", ClampMin = "1"))
    float NavigationNearGoalThreshold = 60.0f;

    /** 远处容许更大的目标位移 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路", meta = (DisplayName = "远距离目标移动阈值", Units = "cm", ClampMin = "1"))
    float NavigationFarGoalThreshold = 180.0f;

    /** 追击路径即使目标静止也定期核验 巡逻有效路径不定时重算 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路", meta = (DisplayName = "追击路径最长复用时间", Units = "s", ClampMin = "0.1"))
    float NavigationMaxPathAge = 4.0f;

    /** 实际无进展持续此秒数后重算路径 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路", meta = (ClampMin = "0.1", DisplayName = "卡住检测时间"))
    float NavigationStuckDuration = 1.5f;

    /** 路径或脱困连续失败次数上限 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路", meta = (ClampMin = "1", ClampMax = "10", DisplayName = "寻路失败上限"))
    int32 NavigationFailureLimit = 3;

    /** 排除失败目标当前位置的秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路", meta = (ClampMin = "0.1", DisplayName = "不可达重试间隔"))
    float NavigationRetryDuration = 4.0f;

    /** 有局部预算时更新前方障碍与绕行目标的最短间隔 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路质量", meta = (DisplayName = "局部检查间隔", Units = "s", ClampMin = "0.05", ClampMax = "0.5"))
    float NavigationFollowInterval = 0.15f;

    /** 普通行进方向的最大侧偏 设为零关闭曲线 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路|行进曲线", meta = (DisplayName = "行走曲线偏角", Units = "deg", ClampMin = "0", ClampMax = "35"))
    float NavigationCurveAngle = 15.0f;

    /** 主要摆动周期 各个体使用固定的相位与周期差异 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路|行进曲线", meta = (DisplayName = "曲线变化周期", Units = "s", ClampMin = "1", ClampMax = "30"))
    float NavigationCurvePeriod = 5.0f;

    /** 跑步与冲刺相对行走的曲线强度 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路|行进曲线", meta = (DisplayName = "跑步曲线比例", ClampMin = "0", ClampMax = "1"))
    float NavigationCurveRunScale = 0.35f;

    /** 到达或可攻击前的这段路程逐渐恢复直行 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路|行进曲线", meta = (DisplayName = "到达前收敛距离", Units = "cm", ClampMin = "1", ClampMax = "3000"))
    float NavigationCurveFadeDistance = 300.0f;

    /** 活体持续坠落且无法恢复支撑时结束该实体 不生成玩家击杀贡献 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "死亡与回收", meta = (DisplayName = "失去支撑回收时间", Units = "s", ClampMin = "5", ClampMax = "120"))
    float UnsupportedLifetime = 20.0f;

    /** 目标附近开始分散接近方向的范围 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路", meta = (DisplayName = "分散接近范围", Units = "cm", ClampMin = "200"))
    float ApproachRange = 650.0f;

    /** 各个体接近目标时的横向分散尺度 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "寻路", meta = (DisplayName = "接近横向分散", Units = "cm", ClampMin = "0", ClampMax = "150"))
    float ApproachSpread = 100.0f;

    /** 逻辑球形碰撞半径 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "0.0", DisplayName = "碰撞半径"))
    float CollisionRadius = 45.0f;

    /** 逻辑胶囊中心到脚底的距离 包含端部半球 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "1.0", DisplayName = "胶囊半高"))
    float CapsuleHalfHeight = 90.0f;

    /** 允许跨越的小台阶高度 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "0.0", DisplayName = "台阶高度"))
    float MaxStepHeight = 35.0f;

    /** 支撑面的最大可行走倾角 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "移动与地面", meta = (ClampMin = "0.0", ClampMax = "80.0", DisplayName = "最大坡度"))
    float MaxWalkableSlopeAngle = 50.0f;

    /** 邻居查询范围 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "群体避让", meta = (ClampMin = "0.0", DisplayName = "邻近搜索半径"))
    float NeighborSearchRadius = 400.0f;

    /** 避让权重 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "群体避让", meta = (ClampMin = "0.0", DisplayName = "避让权重"))
    float AvoidanceWeight = 2.0f;

    /** 攻击距离 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "攻击", meta = (ClampMin = "0.0", DisplayName = "攻击范围"))
    float AttackRange = 155.0f;

    /** 攻击伤害 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "攻击", meta = (ClampMin = "0.0", DisplayName = "攻击伤害"))
    float AttackDamage = 18.0f;

    /** 攻击间隔 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "攻击", meta = (ClampMin = "0.0", DisplayName = "攻击冷却时间"))
    float AttackCooldown = 0.95f;

    /** 每次攻击按出生身份与攻击编号确定间隔差异 不改变前摇命中时刻 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "攻击", meta = (ClampMin = "0.0", ClampMax = "0.3", DisplayName = "攻击间隔偏差"))
    float AttackCooldownVariation = 0.15f;

    /** 攻击命中前摇 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "攻击", meta = (ClampMin = "0.0", DisplayName = "攻击前摇时间"))
    TArray<float> AttackWindup = {0.35f};

    /** 攻击后摇 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "攻击", meta = (ClampMin = "0.0", DisplayName = "攻击恢复时间"))
    TArray<float> AttackRecovery = {0.45f};


    /** 爬行攻击各变体的原始接触秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "攻击", meta = (DisplayName = "爬行攻击接触秒数"))
    TArray<float> CrawlAttackWindup = {0.35f};

    /** 爬行攻击接触后剩余的原始秒数 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "攻击", meta = (DisplayName = "爬行攻击恢复秒数"))
    TArray<float> CrawlAttackRecovery = {0.45f};

    /**
     * @param Seed	出生种子
     * @param ActionId	当前动作编号 与动画图选择规则一致
     * @param bCrawling	是否使用爬行动作
     * @return 选定动作的接触秒数与恢复秒数
     */
    FVector2D ResolveAttackTiming(uint32 Seed, uint32 ActionId, bool bCrawling) const;

    /**
     * @param Windups	所用步态的命中前摇序列
     * @param Recoveries	所用步态的命中后摇序列
     * @param Seed	出生种子
     * @param ActionId	动作编号
     * @return 对应动作的前摇与后摇
     */
    static FVector2D SelectAttackTiming(TConstArrayView<float> Windups, TConstArrayView<float> Recoveries,
        uint32 Seed, uint32 ActionId);


    /** @return 参数是否合法 */
    bool IsValid() const;

#if WITH_EDITOR
    /** @param Context	资产校验说明 @return 逻辑参数与模板引用是否有效 */
    virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
