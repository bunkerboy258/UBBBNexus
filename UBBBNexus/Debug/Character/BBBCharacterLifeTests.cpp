#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Character/Input/AuthorityFact/Life/FBBBCharacterLifeAuthorityFactPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Locomotion/FBBBJumpLocalControlPacket.h"
#include "BBBWork/UBBBNexus/Character/Input/LocalControl/Item/FBBBCharacterItemSelectLocalControlPacket.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"
#include "Misc/ScopeExit.h"

/** 经真实角色主管线验证生命与动作限制 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBBBCharacterLifeTest, "BBB.Character.Life",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBBBCharacterLifeTest::RunTest(const FString &Parameters)
{
    const auto Initialization = UWorld::InitializationValues()
                                    .AllowAudioPlayback(false)
                                    .CreatePhysicsScene(true)
                                    .CreateNavigation(false)
                                    .CreateAISystem(false);
    UWorld *World =
        UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Initialization);
    if (!TestNotNull(TEXT("隔离角色世界"), World))
    {
        return false;
    }
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT
    {
        World->EndPlay(EEndPlayReason::Quit);
        GEngine->DestroyWorldContext(World);
        World->DestroyWorld(false);
    };
    UClass *CharacterClass =
        LoadClass<ABBBCharacter>(nullptr, TEXT("/Game/_Project/Characters/BBBC_MMC/BBBC_MMC_0.BBBC_MMC_0_C"));
    if (!TestNotNull(TEXT("生产角色蓝图"), CharacterClass))
    {
        return false;
    }
    AActor *Floor = World->SpawnActor<AActor>();
    UBoxComponent *Ground = NewObject<UBoxComponent>(Floor);
    Floor->SetRootComponent(Ground);
    Ground->SetBoxExtent(FVector(10000.0f, 10000.0f, 10.0f));
    Ground->SetCollisionProfileName(TEXT("BlockAll"));
    Ground->RegisterComponent();
    Floor->SetActorLocation(FVector(0.0f, 0.0f, -10.0f));
    APlayerController *Controller = World->SpawnActor<APlayerController>();
    ABBBCharacter *Character =
        World->SpawnActor<ABBBCharacter>(CharacterClass, FVector(0.0f, 0.0f, 100.0f), FRotator::ZeroRotator);
    if (!TestNotNull(TEXT("角色"), Character) || !TestNotNull(TEXT("控制者"), Controller))
    {
        return false;
    }
    ULocalPlayer *LocalPlayer = NewObject<ULocalPlayer>(GEngine);
    LocalPlayer->PlayerController = Controller;
    Controller->Player = LocalPlayer;
    Controller->Possess(Character);
    TestTrue(TEXT("因果角色具备真实本地玩家身份"), Character->IsLocallyControlled());
    World->InitializeActorsForPlay(FURL());
    World->SetBegunPlay(true);
    Controller->DispatchBeginPlay();
    Character->DispatchBeginPlay();
    const auto Step = [&]()
    {
        for (TActorIterator<ABBBCharacter> Iterator(World); Iterator; ++Iterator)
        {
            Iterator->Tick(0.1f);
            Iterator->GetCharacterMovement()->TickComponent(0.1f, LEVELTICK_All, nullptr);
        }
        World->Tick(LEVELTICK_All, 0.1f);
    };
    const auto Damage = [&](float Amount, const FVector& Direction = FVector::ForwardVector)
    {
        Character->SubmitInput(FBBBCharacterDamageLocalControlPacket{{FBBBHitContribution{Amount, TEXT("spine_03"), Character->GetActorLocation(), Direction}}});
    };
    Step();
    const float MaxHealth = Character->GetCharacterConfig().MaximumHealth;
    const float MaxArmor = Character->GetCharacterConfig().MaximumArmor;
    const float DownedHealth = Character->GetCharacterConfig().DownedHealth;
    TestEqual(TEXT("初始最大生命"), Character->GetHealth(), MaxHealth);
    TestEqual(TEXT("初始最大护甲"), Character->GetArmor(), MaxArmor);
    TestTrue(TEXT("出生为正常状态"), Character->GetLifePhase() == EBBBCharacterLifePhase::Alive);

    Character->SubmitInput(FBBBCharacterItemAddLocalControlPacket{{TEXT("ModernWeapons_Rifle_01")}, {1}});
    Step();
    Character->SubmitInput(FBBBCharacterItemSelectLocalControlPacket{{0}});
    Step();
    ABBBEquipment *SelectedEquipment = Character->GetHeldEquipment();
    TestNotNull(TEXT("真实装备已被选择"), SelectedEquipment);

    APlayerController *TeammateController = World->SpawnActor<APlayerController>();
    APawn *Teammate = World->SpawnActor<APawn>();
    TeammateController->Possess(Teammate);
    FHitResult Hit;
    Hit.BoneName = TEXT("spine_02");
    Hit.ImpactPoint = Character->GetActorLocation();
    FPointDamageEvent FriendlyHit(25.0f, Hit, FVector::ForwardVector, nullptr);
    Character->TakeDamage(25.0f, FriendlyHit, TeammateController, Teammate);
    Step();
    TestEqual(TEXT("护甲优先吸收伤害"), Character->GetArmor(), FMath::Max(0.0f, MaxArmor - 25.0f));
    TestEqual(TEXT("护甲未破时不扣生命"), Character->GetHealth(), MaxHealth);

    Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Character->Crouch();
    Character->GetCharacterMovement()->Crouch();
    TestTrue(TEXT("致倒地前确实处于蹲伏"), Character->bIsCrouched);
    AActor *Ceiling = World->SpawnActor<AActor>();
    UBoxComponent *Overhead = NewObject<UBoxComponent>(Ceiling);
    Ceiling->SetRootComponent(Overhead);
    Overhead->SetBoxExtent(FVector(200.0f, 200.0f, 10.0f));
    Overhead->SetCollisionProfileName(TEXT("BlockAll"));
    Overhead->RegisterComponent();
    Ceiling->SetActorLocation(FVector(0.0f, 0.0f, 140.0f));

    // 低顶场景验证动画倒地胶囊。定向致倒会进入布娃娃，由下方冲击场景单独覆盖。
    Damage(MaxArmor + MaxHealth + 100.0f, FVector::ZeroVector);
    Damage(50.0f);
    Step();
    TestTrue(TEXT("致倒地命中不溢出"), Character->GetLifePhase() == EBBBCharacterLifePhase::Downed);
    TestEqual(TEXT("倒地清空护甲"), Character->GetArmor(), 0.0f);
    TestEqual(TEXT("同帧后续独立命中仍扣倒地生命"), Character->GetHealth(), DownedHealth - 50.0f);
    TestFalse(TEXT("倒地收起装备"), Character->IsItemUsable());
    TestTrue(TEXT("倒地保留原装备实例和绑定"), Character->GetHeldEquipment() == SelectedEquipment);
    Character->SubmitInput(FBBBCharacterItemSelectLocalControlPacket{{INDEX_NONE}});
    const float Yaw = Character->GetActorRotation().Yaw;
    FBBBCharacterMovementLocalControlPacket Move;
    Move.MoveWorld = FVector(1, 1, 0);
    Move.FacingWorld = FRotator(0, Yaw + 90.0f, 0);
    Character->SubmitInput(Move);
    Character->SubmitInput(FBBBJumpLocalControlPacket{});
    Character->SubmitInput(FBBBRunLocalControlPacket{true});
    Character->SubmitInput(FBBBCrouchLocalControlPacket{true});
    Step();
    TestEqual(TEXT("没有自动回血或自动流血"), Character->GetHealth(), DownedHealth - 50.0f);
    TestTrue(TEXT("倒地等待救援时不产生水平移动"), Character->GetVelocity().Size2D() <= 0.1f);
    TestTrue(TEXT("倒地观察输入不旋转身体"),
             FMath::IsNearlyZero(FMath::FindDeltaAngleDegrees(Yaw, Character->GetActorRotation().Yaw), 0.1f));
    TestFalse(TEXT("倒地不能奔跑"), Character->RuntimeData.Locomotion.ReadLocomotionState().bRun);
    TestFalse(TEXT("倒地不能蹲伏"), Character->bIsCrouched);
    TestEqual(TEXT("低顶蹲伏倒地后应用独立胶囊"), Character->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(),
              40.0f);
    TestEqual(TEXT("低顶倒地保持正确网格底部偏移"), static_cast<float>(Character->GetMesh()->GetRelativeLocation().Z),
              -40.0f);
    TestTrue(TEXT("倒地拒绝选择变化并保留原选择"), Character->GetHeldEquipment() == SelectedEquipment);

    ABBBCharacter *Mirror =
        World->SpawnActor<ABBBCharacter>(CharacterClass, FVector(500.0f, 0.0f, 100.0f), FRotator::ZeroRotator);
    if (!TestNotNull(TEXT("中途加入的角色副本"), Mirror))
    {
        return false;
    }
    Mirror->SubmitInput(FBBBCharacterLifeAuthorityFactPacket{{EBBBCharacterLifePhase::Downed},
                                                             {150.0f},
                                                             {0.0f},
                                                             {10},
                                                             {5},
                                                             {TEXT("spine_02")},
                                                             {Mirror->GetActorLocation()},
                                                             {FVector::ForwardVector}, {10}, {false}, {1}});
    Step();
    TestEqual(TEXT("首份当前快照还原倒地生命"), Mirror->GetHealth(), 150.0f);
    TestEqual(TEXT("首份当前快照还原倒地护甲为零"), Mirror->GetArmor(), 0.0f);
    TestTrue(TEXT("首份当前快照不重演旧受击"),
             Mirror->RuntimeData.Life.ReadHitState().Time < World->GetTimeSeconds() - 0.25);
    Mirror->SubmitInput(FBBBCharacterLifeAuthorityFactPacket{{EBBBCharacterLifePhase::Alive},
                                                             {MaxHealth},
                                                             {MaxArmor},
                                                             {9},
                                                             {4},
                                                             {TEXT("spine_02")},
                                                             {Mirror->GetActorLocation()},
                                                             {FVector::ForwardVector}, {9}, {false}, {1}});
    Step();
    TestEqual(TEXT("迟到结果不能覆盖较新生命"), Mirror->GetHealth(), 150.0f);

    FBBBHitContribution Left;
    Left.AddVelocity = FVector(100, 0, 0);
    Left.AddHoldSeconds = 0.2f;
    FBBBHitContribution Right;
    Right.AddVelocity = FVector(0, 200, 0);
    Right.AddHoldSeconds = 0.3f;
    Character->SubmitInput(FBBBCharacterDamageLocalControlPacket{{Left}});
    Character->SubmitInput(FBBBCharacterDamageLocalControlPacket{{Right}});
    Step();
    const auto& Impact = Character->RuntimeData.Life.ReadHitState();
    TestEqual(TEXT("同帧零伤击飞不扣血"), Character->GetHealth(), DownedHealth - 50.0f);
    TestTrue(TEXT("两次速度贡献相加"), Impact.ImpactVelocity.Equals(FVector(100, 200, 0)));
    TestEqual(TEXT("保持时间取最大值"), Impact.ImpactHoldSeconds, 0.3f);
    Damage(DownedHealth - 50.0f);
    Step();
    TestTrue(TEXT("倒地生命清零后死亡"), Character->GetLifePhase() == EBBBCharacterLifePhase::Dead);
    TestEqual(TEXT("死亡生命为零"), Character->GetHealth(), 0.0f);
    TestTrue(TEXT("死亡关闭角色移动"), Character->GetCharacterMovement()->MovementMode == MOVE_None);
    TestTrue(TEXT("死亡移交全身物理表现"),
             Character->RuntimeData.PhysicalPresentation.ReadPhysicalPresentationState().bRagdoll);
    const uint64 Revision = Character->RuntimeData.Life.ReadLifeState().Revision;
    Damage(50.0f);
    Step();
    TestEqual(TEXT("死亡后重复命中不生成新生命结果"), Character->RuntimeData.Life.ReadLifeState().Revision, Revision);
    return true;
}
#endif
