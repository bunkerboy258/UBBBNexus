#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ActionSystem/Processors/BBBMeleeActionProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/BBBMeleeEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Config/BBBMeleeDefinition.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Melee/Logic/System/ActionSystem/DomainData/Context/BBBMeleeActionUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"

void FBBBMeleeActionProcessor::Stop(FBBBMeleeRuntimeData &Data)
{
    auto &State = Data.Action.ActionState;
    State.bAttacking = false;
    State.AttackId.Invalidate();
    State.AttackTime = 0.0;
    State.bContactOpen = false;
    State.ActionToken = INDEX_NONE;
    State.ContactToken = INDEX_NONE;
    State.bHasPreviousPose = false;
    State.HitActors.Reset();
    State.HitEntities.Reset();
}
void FBBBMeleeActionProcessor::Update(FBBBMeleeActionUpdateContext &Context)
{
    auto &State = Context.RuntimeData.Action.ActionState;
    const auto &Input = Context.RuntimeData.Action.ReadMeleeActionInputState();
    // 镜像使用收到的动作状态 不再按本机玩家的输入推进同一动作
    if (!Context.bCausal)
    {
        State.bContactOpen = false;
        return;
    }



    if (Input.bEquip)
    {
        State.bHide = Context.Definition.bHideOnEquip;
    }

    // 动作和接触区间各有自己的编号 结束通知只能结束对应的那一次
    for (int32 Token : Input.BeginActions)
    {
        if (State.bAttacking && State.ActionToken == INDEX_NONE)
        {
            State.ActionToken = Token;
        }
    }
    for (int32 Token : Input.BeginContacts)
    {
        if (State.bAttacking && State.ActionToken != INDEX_NONE && State.ContactToken == INDEX_NONE)
        {
            State.ContactToken = Token;
            State.bContactOpen = true;
            State.bHasPreviousPose = false;
            UE_LOG(LogTemp, Log, TEXT("[BBBMelee] Window opened Attack=%d Token=%d"), State.AttackSequence, Token);
        }
    }
    for (int32 Token : Input.EndContacts)
    {
        if (Token == State.ContactToken)
        {
            State.bContactOpen = false;
            State.ContactToken = INDEX_NONE;
            State.bHasPreviousPose = false;
        }
    }
    for (int32 Token : Input.EndActions)
    {
        if (Token == State.ActionToken)
        {
            Stop(Context.RuntimeData);
            UE_LOG(LogTemp, Log, TEXT("[BBBMelee] Attack ended Sequence=%d"), State.AttackSequence);
        }
    }
    if (!Input.bPrimary || State.bAttacking || !Context.Character.CanSpendStamina())
    {
        return;
    }
    const double Time = Context.World.GetTimeSeconds();
    if (Time - State.LastAttackTime < Context.Definition.AttackInterval)
    {
        return;
    }
    Stop(Context.RuntimeData);
    ++State.AttackSequence;
    State.AttackId = FGuid::NewGuid();
    State.AttackTime = FPlatformTime::Seconds();
    State.LastAttackTime = Time;
    State.bAttacking = true;
    UE_LOG(LogTemp, Log, TEXT("[BBBMelee] Attack started Equipment=%s Sequence=%d Time=%.3f"),
        *Context.Equipment.GetEquipmentId().ToString(), State.AttackSequence, Time);
}
