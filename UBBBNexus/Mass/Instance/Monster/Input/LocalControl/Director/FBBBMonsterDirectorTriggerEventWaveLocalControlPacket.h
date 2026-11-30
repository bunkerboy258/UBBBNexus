#pragma once
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterDirectorDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterDirectorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterDirectorSpawnFragment.h"

struct FBBBMonsterDirectorInputFragment;

/** 触发配置中的具名预制事件波次 */
struct FBBBMonsterDirectorTriggerEventWaveLocalControlPacket final
{
    using FInputFragment = FBBBMonsterDirectorInputFragment;

    /** 本帧待触发的事件及各自的目标玩家编号 */
    TMap<FName, int32> Events;

    bool IsValid() const
    {
        return !Events.IsEmpty();
    }

    bool CanApply(const FBBBMonsterDirectorFragment& State, const FBBBMonsterDirectorSpawnFragment&) const
    {
        if (!State.InstanceId.IsValid() || !State.bRunning || !State.Definition.IsValid())
        {
            return false;
        }
        return true;
    }

    void Apply(FBBBMonsterDirectorFragment& State, FBBBMonsterDirectorSpawnFragment&) const
    {
        for (const auto& Entry : Events)
        {
            const auto* Wave = State.Definition->FindEventWave(Entry.Key);
            if (!Wave || Entry.Value < INDEX_NONE || State.TriggeredModuleEvents.Contains(Entry.Key))
            {
                continue;
            }
            auto* Event = State.ActiveEvents.FindByPredicate([&Entry](const FBBBMonsterDirectorActiveEvent& Active)
            {
                return Active.EventId == Entry.Key;
            });
            if (!Event)
            {
                Event = &State.ActiveEvents.AddDefaulted_GetRef();
            }
            *Event = FBBBMonsterDirectorActiveEvent();
            Event->EventId = Entry.Key;
            Event->InitialTargetPlayerId = Entry.Value;
            if (Wave->Rounds != INDEX_NONE)
            {
                State.TriggeredModuleEvents.Add(Entry.Key);
            }
        }
    }
};
