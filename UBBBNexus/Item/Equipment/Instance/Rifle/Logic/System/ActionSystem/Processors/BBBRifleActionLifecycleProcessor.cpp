#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleActionLifecycleProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/Context/BBBRifleActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"

void FBBBRifleActionLifecycleProcessor::Initialize(FBBBRifleRuntimeData &Data, const UBBBRifleDefinition &Definition)
{
    auto &State = Data.Action.ActionState;
    State.AmmoCapacity = FMath::Max(1, Definition.AmmoCapacity);
    State.LoadedAmmo = State.AmmoCapacity;
}

void FBBBRifleActionLifecycleProcessor::Stop(FBBBRifleRuntimeData &Data)
{
    Data.Action.ActionState.bFireBlocked = false;
    Data.Action.ActionState.bIsReloading = false;
    Data.Action.ActionState.bMagazineInserted = false;
    Data.Action.ActionState.bReloadCompletedThisFrame = false;
    Data.Action.ActionState.NextFireTimeSeconds = 0.0f;
    Data.Action.ActionState.PendingPrimaryUntilSeconds = -1.0f;
}

void FBBBRifleActionLifecycleProcessor::FinishFrame(FBBBRifleActionUpdateContext &Context)
{
    // 两条路径都记录本轮已处理的动作. 控制权切换后不重复处理旧序号.
    auto &State = Context.RuntimeData.Action.ActionState;
    State.LastProcessedFireSequence = State.FireSequence;
    // 镜像可能先挂接后收到装备数据 空白帧不能充当发射序号基线
    State.bHasProcessedFrame = Context.bCausal || State.FireRevision != 0;

    // 清理本轮已解析的请求. 留给下一轮的公共输入仍在 Parse 槽位中.
    auto &Input = Context.RuntimeData.Action.ActionInputState;
    Input.bEquipRequested = false;
    Input.bBlockFireRequested = false;
    Input.bAllowFireRequested = false;
    Input.bPrimaryRequested = false;
    Input.PrimaryPressCount = 0;
    Input.bReloadRequested = false;
    Input.bLoadMagazineRequested = false;
    Input.bInterruptReloadRequested = false;
}
