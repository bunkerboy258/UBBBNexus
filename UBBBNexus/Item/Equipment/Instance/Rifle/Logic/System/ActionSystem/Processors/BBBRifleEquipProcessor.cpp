#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleEquipProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/Context/BBBRifleActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"

void FBBBRifleEquipProcessor::Update(FBBBRifleActionUpdateContext &Context)
{
    const auto &Input = Context.RuntimeData.Action.ReadRifleActionInputState();
    auto &State = Context.RuntimeData.Action.ActionState;
    // 先发布控制端和镜像共用的本帧标记. 镜像的动作结果已由输入解析写入.
    State.bEquippedThisFrame = Input.bEquipRequested;
    if (Context.bCausal && Input.bEquipRequested)
    {
        State.bHide = Context.Definition.bHideOnEquip;
    }
}
