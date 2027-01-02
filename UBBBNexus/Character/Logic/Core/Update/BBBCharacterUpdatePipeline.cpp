#include "BBBWork/UBBBNexus/Character/Logic/Core/Update/BBBCharacterUpdatePipeline.h"

#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/BBBEquipment.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/Processors/BBBCharacterHitReactionComponent.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"

void FBBBCharacterUpdatePipeline::Initialize(ABBBCharacter &InCharacter)
{
    Character = &InCharacter;

    // 角色领域依赖完成装配后   才允许 CMC 后阶段运行
    LateUpdateTick.SetTickFunctionEnable(true);
    PostPhysicsTick.SetTickFunctionEnable(true);
}

//------------------------------------------------------------------------------

void FBBBCharacterUpdatePipeline::RegisterTickFunctions(
    ABBBCharacter &InCharacter,
    const bool bRegister)
{
    Character = &InCharacter;

    UCharacterMovementComponent *Movement = InCharacter.GetCharacterMovement();
    USkeletalMeshComponent *CharacterMesh = InCharacter.GetMesh();
    if (!Movement || !CharacterMesh)
    {
        return;
    }

    // 注册: 固定整帧执行顺序
    // 物理前: 角色主 Tick(Update) -> CMC -> LateUpdate -> CharacterMesh(动画) -> HitReaction -> PhysicalAnimation
    // 物理后: PostPhysicsTick(读取物理刚体结果并让角色跟上布偶)
    if (bRegister)
    {
        // 1. 角色主 Tick(Update) -> CMC
        // 先算输入与玩法逻辑 再让 CMC 执行移动
        Movement->PrimaryComponentTick.AddPrerequisite(&InCharacter, InCharacter.PrimaryActorTick);

        // 2. CMC -> LateUpdateTick
        // 同在物理前默认不保证先后 等 CMC 走完再读真实速度 加速度和落地状态
        LateUpdateTick.bCanEverTick = true;
        LateUpdateTick.bStartWithTickEnabled = false;
        LateUpdateTick.TickGroup = TG_PrePhysics;
        LateUpdateTick.Target = &InCharacter;
        LateUpdateTick.Pipeline = this;
        LateUpdateTick.SetTickFunctionEnable(InCharacter.HasActorBegunPlay());
        LateUpdateTick.AddPrerequisite(Movement, Movement->PrimaryComponentTick);
        LateUpdateTick.RegisterTickFunction(InCharacter.GetLevel());

        // 3. LateUpdateTick -> CharacterMesh(动画)
        // 等 LateUpdate 把最新移动结果写给动画后再更新骨骼 避免动画慢一帧
        CharacterMesh->PrimaryComponentTick.AddPrerequisite(&InCharacter, LateUpdateTick);

        // 4. CharacterMesh(动画) -> HitReaction -> PhysicalAnimation
        // 先摆好动画姿势 再叠物理受击 最后交给物理动画推给物理引擎
        InCharacter.HitReaction->AddTickPrerequisiteComponent(CharacterMesh);
        InCharacter.PhysicalAnimation->AddTickPrerequisiteComponent(InCharacter.HitReaction);

        // 5. 物理模拟后 -> PostPhysicsTick
        // 物理结束后直接读取刚体真实位置并让角色本体跟上布偶
        PostPhysicsTick.bCanEverTick = true;
        PostPhysicsTick.bStartWithTickEnabled = false;
        PostPhysicsTick.TickGroup = TG_PostPhysics;
        PostPhysicsTick.EndTickGroup = TG_PostPhysics;
        PostPhysicsTick.Target = &InCharacter;
        PostPhysicsTick.Pipeline = this;
        PostPhysicsTick.bAfterPhysics = true;
        PostPhysicsTick.SetTickFunctionEnable(InCharacter.HasActorBegunPlay());
        PostPhysicsTick.AddPrerequisite(CharacterMesh, CharacterMesh->PrimaryComponentTick);
        PostPhysicsTick.RegisterTickFunction(InCharacter.GetLevel());
        return;
    }

    // 注销: 按上面 5 -> 1 的反顺序拆掉所有依赖与自定义 Tick
    PostPhysicsTick.RemovePrerequisite(CharacterMesh, CharacterMesh->PrimaryComponentTick);
    PostPhysicsTick.UnRegisterTickFunction();
    PostPhysicsTick.Pipeline = nullptr;
    PostPhysicsTick.Target = nullptr;

    InCharacter.PhysicalAnimation->RemoveTickPrerequisiteComponent(InCharacter.HitReaction);
    InCharacter.HitReaction->RemoveTickPrerequisiteComponent(CharacterMesh);

    CharacterMesh->PrimaryComponentTick.RemovePrerequisite(&InCharacter, LateUpdateTick);

    LateUpdateTick.RemovePrerequisite(Movement, Movement->PrimaryComponentTick);
    LateUpdateTick.UnRegisterTickFunction();
    LateUpdateTick.Pipeline = nullptr;
    LateUpdateTick.Target = nullptr;

    Movement->PrimaryComponentTick.RemovePrerequisite(&InCharacter, InCharacter.PrimaryActorTick);
}

//------------------------------------------------------------------------------

void FBBBCharacterUpdatePipeline::Update(const float DeltaSeconds)
{
    if (!Character)
    {
        return;
    }

    const UWorld *World = Character->GetWorld();
    if (!World)
    {
        return;
    }

    // 在帧开始时取一次时间和控制权 后面各系统用同一份数据
    FBBBCharacterWorldState &WorldState = Character->RuntimeData.External.WorldState;
    WorldState.FrameDeltaSeconds = DeltaSeconds;
    WorldState.WorldTimeSeconds = World->GetTimeSeconds();
    const auto *Clock = World->GetGameState();
    WorldState.ActionTime = Clock ? Clock->GetServerWorldTimeSeconds() : WorldState.WorldTimeSeconds;

    FBBBCharacterNetworkIdentityState &NetworkIdentityState =
        Character->RuntimeData.External.NetworkIdentityState;
    NetworkIdentityState.bHasAuthority = Character->HasAuthority();
    NetworkIdentityState.bLocallyControlled = Character->IsLocallyControlled();
    NetworkIdentityState.bIsMirror = !NetworkIdentityState.bLocallyControlled;
    
    // 先按本帧身份解析输入. 后续系统读取同一份黑板中的控制状态.
    Character->ParseSystem.Update();

    if (NetworkIdentityState.bIsMirror)
    {
        Character->InteractionSystem.Update();
        Character->CameraSystem.Update();
        Character->AppearanceSystem.Update();
        Character->LifeSystem.Update();
        Character->PhysicalPresentationSystem.Update();
        Character->TraversalSystem.Update();
        Character->InteractionSystem.UpdateUsage();
        Character->LocomotionSystem.Update();
        Character->StaminaSystem.Update();
    }
    else
    {
        Character->ItemSystem.Update();
        Character->InteractionSystem.Update();
        Character->CameraSystem.Update();
        Character->AppearanceSystem.Update();
        Character->LifeSystem.Update();
        Character->PhysicalPresentationSystem.Update();
        Character->AimSystem.Update();
        Character->PickupSystem.Update();
        Character->TraversalSystem.Update();
        Character->InteractionSystem.UpdateUsage();
        Character->LocomotionSystem.Update();
        Character->StaminaSystem.Update();
    }

    // 更新网络系统
    Character->NetworkSystem.Update();
}

//------------------------------------------------------------------------------
void FBBBCharacterUpdatePipeline::LateUpdate() const
{
    if (!Character)
    {
        return;
    }

    // CMC结束后  采集移动结果并更新动画
    Character->LocomotionSystem.CaptureMovementFacts();
    Character->AnimationSystem.Update();

}

//物理更新后的结算 目前主要用于布娃娃 未稳定
void FBBBCharacterUpdatePipeline::PostPhysicsUpdate() const
{
    if (!Character)
    {
        return;
    }
    Character->PhysicalPresentationSystem.CapturePhysics();
    Character->LocomotionSystem.FollowRagdoll();
    Character->CameraSystem.UpdateView();
}

void FBBBCharacterUpdatePipeline::RegisterItemTicks(USkeletalMeshComponent &Mesh, AActor &Item)
{
    // 手里物品的位置跟着角色骨骼走 物品更新要同时等角色和网格
    Item.PrimaryActorTick.AddPrerequisite(Mesh.GetOwner(), Mesh.GetOwner()->PrimaryActorTick);
    Item.PrimaryActorTick.AddPrerequisite(&Mesh, Mesh.PrimaryComponentTick);
    if (auto *Equipment = Cast<ABBBEquipment>(&Item))
    {
        auto *EquipmentMesh = Equipment->GetEquipmentSkeletalMesh();
        if (EquipmentMesh)
        {
            EquipmentMesh->PrimaryComponentTick.AddPrerequisite(&Mesh, Mesh.PrimaryComponentTick);
        }
    }
}

void FBBBCharacterUpdatePipeline::RegisterCameraTicks(ABBBCharacter &InCharacter, UActorComponent &Camera)
{
    Camera.PrimaryComponentTick.AddPrerequisite(&InCharacter, InCharacter.CharacterUpdatePipeline.PostPhysicsTick);
}

void FBBBCharacterUpdatePipeline::UnregisterItemTicks(USkeletalMeshComponent &Mesh, AActor &Item)
{
    Item.PrimaryActorTick.RemovePrerequisite(Mesh.GetOwner(), Mesh.GetOwner()->PrimaryActorTick);
    Item.PrimaryActorTick.RemovePrerequisite(&Mesh, Mesh.PrimaryComponentTick);
    if (auto *Equipment = Cast<ABBBEquipment>(&Item))
    {
        auto *EquipmentMesh = Equipment->GetEquipmentSkeletalMesh();
        if (EquipmentMesh)
        {
            EquipmentMesh->PrimaryComponentTick.RemovePrerequisite(&Mesh, Mesh.PrimaryComponentTick);
        }
    }
}
