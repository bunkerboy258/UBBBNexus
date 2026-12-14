#include "BBBWork/UBBBNexus/Character/Logic/Core/Update/BBBCharacterLateUpdate.h"

#include "BBBWork/UBBBNexus/Character/Logic/Core/Update/BBBCharacterUpdatePipeline.h"

void FBBBCharacterLateUpdate::ExecuteTick(
    float DeltaTime,
    ELevelTick TickType,
    ENamedThreads::Type CurrentThread,
    const FGraphEventRef &MyCompletionGraphEvent)
{
    if (!Pipeline)
    {
        return;
    }

    // 两个回调共用这个入口 物理前交给 LateUpdate 物理后再跟随布偶
    if (bAfterPhysics)
    {
        Pipeline->PostPhysicsUpdate();
    }
    else
    {
        Pipeline->LateUpdate();
    }
}
