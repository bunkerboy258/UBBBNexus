#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/DomainData/Definitions/BBBCharacterCameraMode.h"
#include "BBBCharacterViewState.generated.h"

class ABBBPlayerCameraSystem;

/** 一次本地观察期间的相机状态 */
USTRUCT()
struct FBBBCharacterViewState final
{
    GENERATED_BODY()
    /** 已确认的本地观察方式 */
    EBBBCharacterCameraMode Mode = EBBBCharacterCameraMode::None;
    /** 由玩家持有的唯一输出 */
    TWeakObjectPtr<ABBBPlayerCameraSystem> Output;
    /** 最近处理的切换请求 */
    uint64 SwitchRevision = 0;
    /** 上次落脚平面的高度 */
    double FloorZ = 0;
    /** 楼梯造成的待消除高度差 */
    double StepOffset = 0;
    /** 只在连续着地时平滑台阶 */
    bool bGrounded = false;
};
