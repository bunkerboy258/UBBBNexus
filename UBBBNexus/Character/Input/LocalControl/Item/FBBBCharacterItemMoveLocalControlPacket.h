#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/States/BBBCharacterInteractionUseState.h"

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ItemSystem/DomainData/States/BBBCharacterItemOperationState.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/** 本机物品移动交换输入 */
struct FBBBCharacterItemMoveLocalControlPacket final
{
    /** 将武器移入首个空闲武器快捷格 目标在执行时决定 */
    static constexpr int32 FirstEmptyWeaponQuickSlot = INDEX_NONE - 1;

    /** 起始槽位 与目标数组一一对应 */
    TArray<int32> Sources;

    /** 目标槽位 */
    TArray<int32> Targets;
    /** 提交时观察到的源实例 防止排队后移动另一件物品 */
    TArray<FGuid> Instances;

    /**
     * 按提交顺序追加本轮输入记录
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterItemMoveLocalControlPacket &Other)
    {
        Sources.Append(Other.Sources);
        Targets.Append(Other.Targets);
        Instances.Append(Other.Instances);
    }

    /** @return 输入数据格式是否有效 */
    bool IsValid() const
    {
        if (Sources.IsEmpty() || Sources.Num() != Targets.Num() || Sources.Num() != Instances.Num())
        {
            return false;
        }
        for (int32 Index = 0; Index < Sources.Num(); ++Index)
        {
            if (Sources[Index] < 0 || Targets[Index] < FirstEmptyWeaponQuickSlot || !Instances[Index].IsValid())
            {
                return false;
            }
        }
        return true;
    }

    /** @param Context	本次输入上下文 @return 当前角色是否拥有真实物品控制权 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return !Context.bIsMirror && !Context.InteractionUse.bBusy && Context.InteractionUse.bSwitchAllowed && (Context.Life.bActionsAllowed && !Context.RescueInputs.bBegin);
    }

    /** @param Context	本次输入上下文 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.ItemOperations.PendingMoveSources.Append(Sources);
        Context.ItemOperations.PendingMoveTargets.Append(Targets);
        Context.ItemOperations.PendingMoveInstances.Append(Instances);
    }
};
