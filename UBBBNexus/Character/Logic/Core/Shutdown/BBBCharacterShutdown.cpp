#include "BBBWork/UBBBNexus/Character/Logic/Core/Shutdown/BBBCharacterShutdown.h"

#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/Processors/BBBCharacterHitReactionComponent.h"

void FBBBCharacterShutdown::Shutdown(ABBBCharacter &Character)
{
    // 先停掉移动和物理之后的回调 避免拆到一半又来读角色数据
    Character.CharacterUpdatePipeline.LateUpdateTick.SetTickFunctionEnable(false);
    Character.CharacterUpdatePipeline.PostPhysicsTick.SetTickFunctionEnable(false);

    if (Character.GetMesh() && Character.HitReaction)
    {
        Character.HitReaction->BindBodyContacts(*Character.GetMesh(), false);
    }
    // 手上的装备可能还在背包里 先解除挂接和显示关系 最后再清理物品实例
    Character.InteractionSystem.Shutdown();
    Character.AppearanceSystem.Shutdown();
    Character.ItemSystem.Shutdown();
    Character.PickupSystem.Shutdown();
}
