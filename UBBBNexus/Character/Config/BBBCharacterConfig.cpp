#include "BBBWork/UBBBNexus/Character/Config/BBBCharacterConfig.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

UBBBCharacterConfig::UBBBCharacterConfig()
{
    // 给拾取成功的提示音设一个默认资源
    static ConstructorHelpers::FObjectFinder<USoundBase> PickupSound(
        TEXT("/Game/_Project/Audio/UI/Click.Click"));
    Pickup.PickupSound = PickupSound.Object;
}
