#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/DomainData/Context/BBBRifleActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/Processors/BBBRifleActionLifecycleProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ActionSystem/BBBRifleActionSystem.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/DomainData/Context/BBBRifleParseUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/ParseSystem/Processors/BBBRifleParseProcessor.h"
#include "BBBWork/UBBBNexus/Player/Camera/BBBPlayerCameraSystem.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/Processors/BBBCharacterCameraImpulseProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/CameraSystem/DomainData/Context/BBBCharacterCameraContext.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"

/** 使用真实输入槽和动作处理验证连点缓冲与连续按住的区别 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBBBWeaponClickTest, "BBB.Equipment.Fire.ClickResponsiveness",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBBBWeaponClickTest::RunTest(const FString &Parameters)
{
    const auto Initialization = UWorld::InitializationValues().AllowAudioPlayback(false)
        .CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false);
    UWorld *World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr,
        true, ERHIFeatureLevel::Num, &Initialization);
    if (!TestNotNull(TEXT("输入验收世界"), World))
    {
        return false;
    }
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT
    {
        GEngine->DestroyWorldContext(World);
        World->DestroyWorld(false);
    };
    auto *Character = World->SpawnActor<ABBBCharacter>();
    auto *Equipment = World->SpawnActor<ABBBRifleEquipment>();
    const auto *SourceDefinition = LoadObject<UBBBRifleDefinition>(nullptr,
        TEXT("/Game/_Project/Characters/Items/Equipment/Rifle/FAL/DA_ModernWeapons_Rifle_01.DA_ModernWeapons_Rifle_01"));
    if (!TestNotNull(TEXT("半自动测试使用的网格和子弹配置"), SourceDefinition))
    {
        return false;
    }
    auto *Definition = NewObject<UBBBRifleDefinition>();
    Definition->EquipmentMesh = SourceDefinition->EquipmentMesh;
    Definition->MuzzleSocketName = SourceDefinition->MuzzleSocketName;
    Definition->ProjectileDefinition = SourceDefinition->ProjectileDefinition;
    Definition->FireInterval = 0.1f;
    Definition->AmmoCapacity = 12;
    Definition->bAutomaticFire = false;
    Equipment->SetOwner(Character);
    Equipment->GetEquipmentSkeletalMesh()->SetSkeletalMesh(Definition->EquipmentMesh);
    Character->SetActorTickEnabled(false);
    Character->GetMesh()->SetComponentTickEnabled(false);
    Equipment->SetActorTickEnabled(false);
    Equipment->GetEquipmentSkeletalMesh()->SetComponentTickEnabled(false);
    auto &Data = Equipment->RuntimeData;
    FBBBRifleActionLifecycleProcessor::Initialize(Data, *Definition);
    const auto Update = [&]()
    {
        FBBBRifleParseUpdateContext Parse{Data, true};
        FBBBRifleParseProcessor::Update(Parse);
        FBBBRifleActionUpdateContext Action{*Equipment, *Character,
            *Equipment->GetEquipmentSkeletalMesh(), *Definition, Data, *World, true};
        FBBBRifleActionSystem::Update(Action);
    };
    const auto Step = [&](const float Seconds, const int32 PressCount)
    {
        World->Tick(LEVELTICK_All, Seconds);
        Equipment->SubmitInput(FBBBEquipmentPrimaryLocalControlPacket<>{PressCount});
        Update();
    };
    const auto &State = Data.Action.ReadRifleActionState();
    Step(0.0f, 1);
    TestEqual(TEXT("独立点击立即射击"), State.FireSequence, 1);
    Step(0.04f, 0);
    Step(0.03f, 1);
    TestEqual(TEXT("冷却内点击不提前开火"), State.FireSequence, 1);
    Step(0.031f, 0);
    TestEqual(TEXT("冷却边缘点击在就绪时执行一次"), State.FireSequence, 2);
    Step(0.2f, 0);
    TestEqual(TEXT("半自动持续按住不会连发"), State.FireSequence, 2);
    Step(0.001f, 1);
    TestEqual(TEXT("下一次真实点击立即响应"), State.FireSequence, 3);
    Step(0.02f, 1);
    Update();
    Step(0.1f, 0);
    TestEqual(TEXT("释放取消尚未就绪的点击"), State.FireSequence, 3);
    Step(0.001f, 1);
    Step(0.02f, 1);
    FBBBRifleActionLifecycleProcessor::Stop(Data);
    Step(0.1f, 0);
    TestEqual(TEXT("生命周期清理不遗留延后射击"), State.FireSequence, 4);

    // 两个静态类型的入口必须写到同一件装备的同一槽位.
    ABBBEquipment &BaseEquipment = *Equipment;
    BaseEquipment.SubmitInput(FBBBEquipmentPrimaryLocalControlPacket<>{2});
    Equipment->SubmitInput(FBBBEquipmentPrimaryLocalControlPacket<>{3});
    FBBBRifleParseUpdateContext Parse{Data, true};
    FBBBRifleParseProcessor::Update(Parse);
    TestEqual(TEXT("同帧有数据输入累加点击事实"), Data.Action.ReadRifleActionInputState().PrimaryPressCount, 5);
    FBBBRifleParseProcessor::Update(Parse);
    TestEqual(TEXT("点击事实只消费一帧"), Data.Action.ReadRifleActionInputState().PrimaryPressCount, 0);
    return true;
}

/** 真实相机收到的同帧外部冲击必须叠加 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBBBWeaponCameraContributionTest, "BBB.Equipment.Fire.CameraContributions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBBBWeaponCameraContributionTest::RunTest(const FString &Parameters)
{
    const auto Initialization = UWorld::InitializationValues().AllowAudioPlayback(false)
        .CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false);
    UWorld *World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr,
        true, ERHIFeatureLevel::Num, &Initialization);
    if (!TestNotNull(TEXT("镜头验收世界"), World))
    {
        return false;
    }
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT
    {
        GEngine->DestroyWorldContext(World);
        World->DestroyWorld(false);
    };
    auto *Character = World->SpawnActor<ABBBCharacter>();
    auto *Controller = World->SpawnActor<APlayerController>();
    auto *Camera = World->SpawnActor<ABBBPlayerCameraSystem>();
    auto *ConfigProperty = FindFProperty<FObjectProperty>(ABBBCharacter::StaticClass(), TEXT("CharacterConfigAsset"));
    if (!TestNotNull(TEXT("相机角色配置字段"), ConfigProperty))
    {
        return false;
    }
    ConfigProperty->SetObjectPropertyValue_InContainer(Character, NewObject<UBBBCharacterConfig>(Character));
    Camera->Initialize(*Character, *Controller);
    FBBBCharacterCameraContext Context{Character->RuntimeData, *Camera, 0.0f};
    Camera->Submit(FBBBPlayerCameraInput{FVector(1.0, 0.1, 0.0)});
    Camera->Submit(FBBBPlayerCameraInput{FVector(2.0, 0.2, 0.0)});
    FBBBCharacterCameraImpulseProcessor::Update(Context);
    TestTrue(TEXT("同帧俯仰冲击相加"), FMath::IsNearlyEqual(Controller->GetControlRotation().Pitch, 3.0, 0.001));
    TestTrue(TEXT("同帧水平冲击相加"), FMath::IsNearlyEqual(Controller->GetControlRotation().Yaw, 0.3, 0.001));
    FBBBCharacterCameraImpulseProcessor::Update(Context);
    TestTrue(TEXT("已消费冲击不会重复应用"), FMath::IsNearlyEqual(Controller->GetControlRotation().Pitch, 3.0, 0.001));
    const FVector Eye = Character->GetActorLocation() + FVector(4, 6, 67);
    const FVector Wall = Eye + FVector(49, 0, 0);
    const FVector NearPose = Camera->UpdateAimDepth(Eye, FVector::ForwardVector, Wall);
    TestTrue(TEXT("近墙姿势目标在枪口前且不偏离视线"),
        NearPose.X > Eye.X + 90 && NearPose.Y == Eye.Y && NearPose.Z == Eye.Z);
    Camera->ResetAimDepth();
    const FVector Shoulder = Eye + FVector(-155, 40, 0);
    const FVector FarTarget = Shoulder + FVector(2000, 0, 0);
    TestTrue(TEXT("切换观察方式后远处瞄准不沿用贴墙深度"),
        Camera->UpdateAimDepth(Shoulder, FVector::ForwardVector, FarTarget).Equals(FarTarget));
    return true;
}
#endif
