#pragma once

#include "CoreMinimal.h"
#include "BBBMinigunSpeedRecoilModifiers.generated.h"

/** 转管机枪按地面水平速度归一化的后坐抑制 速度 0 用下列倍率 达到参考速度后回到 1 可与下蹲叠加 */
USTRUCT(BlueprintType)
struct FBBBMinigunSpeedRecoilModifiers
{
	GENERATED_BODY()

	/** 速度为 0 时的轨迹幅度倍率 无单位 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "枪口后坐力", meta = (DisplayPriority = "1", ClampMin = "0.00", DisplayName = "静止轨迹幅度倍率", ToolTip = "无单位 1 不变 小于 1 抑制静止后坐力轨迹 0 无轨迹偏移 随地面水平速度向 1 插值 可与下蹲倍率相乘"))
	float RecoilScale = 0.65f;

	/** 速度为 0 时的后向震动倍率 无单位 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "后向震动", meta = (DisplayPriority = "2", ClampMin = "0.00", DisplayName = "静止后向震动倍率", ToolTip = "无单位 1 不变 小于 1 抑制静止后向震动 0 无震动 随地面水平速度向 1 插值 最终动画权重限制为 0 到 1"))
	float BackwardRecoilScale = 0.65f;

	/** 速度为 0 时的镜头冲击倍率 无单位 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "镜头后坐力", meta = (DisplayPriority = "3", ClampMin = "0.00", DisplayName = "静止镜头冲击倍率", ToolTip = "无单位 1 不变 小于 1 抑制静止每枪镜头冲击及随机幅度 0 无镜头冲击 随地面水平速度向 1 插值"))
	float CameraImpulseScale = 0.6f;

	/** 地面水平速度归一化参考 单位厘米每秒 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "速度", meta = (DisplayPriority = "4", ClampMin = "1.0", DisplayName = "参考速度", ToolTip = "单位厘米每秒 地面水平速度达到此值后抑制倍率回到 1 低于此值按速度比例从静止倍率插值到 1"))
	float ReferenceSpeed = 350.0f;
};