#pragma once
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterDirectorFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterDirectorSpawnFragment.h"

struct FBBBMonsterDirectorInputFragment;

/** 停止同一帧汇入的一组预制波次 None 表示停止全部 */
struct FBBBMonsterDirectorStopEventWaveLocalControlPacket final
{
    using FInputFragment = FBBBMonsterDirectorInputFragment;

    TSet<FName> EventIds;

    bool IsValid() const
    {
        return !EventIds.IsEmpty();
    }

    bool CanApply(const FBBBMonsterDirectorFragment& State, const FBBBMonsterDirectorSpawnFragment&) const
    {
        return State.InstanceId.IsValid();
    }

    void Apply(FBBBMonsterDirectorFragment& State, FBBBMonsterDirectorSpawnFragment&) const
    {
        if (EventIds.Contains(NAME_None))
        {
            State.ActiveEvents.Reset();
            State.Queue.RemoveAll([](const FBBBMonsterDirectorQueuedRequest& Item)
            {
                return Item.Source == EBBBMonsterSpawnSource::EventWave;
            });
            State.Reason = TEXT("已停止全部预制波次");
            return;
        }
        State.ActiveEvents.RemoveAll([this](const FBBBMonsterDirectorActiveEvent& Event)
        {
            return EventIds.Contains(Event.EventId);
        });
        State.Queue.RemoveAll([this](const FBBBMonsterDirectorQueuedRequest& Item)
        {
            return Item.Source == EBBBMonsterSpawnSource::EventWave && EventIds.Contains(Item.EventId);
        });
        State.Reason = FString::Printf(TEXT("已处理 %d 个预制波次停止请求"), EventIds.Num());
    }
};
