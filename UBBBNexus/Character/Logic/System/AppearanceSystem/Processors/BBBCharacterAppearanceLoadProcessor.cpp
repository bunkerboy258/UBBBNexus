#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/Processors/BBBCharacterAppearanceLoadProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/DomainData/Context/BBBCharacterAppearanceUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Wearable/Catalog/BBBWearableCatalog.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

void FBBBCharacterAppearanceLoadProcessor::Update(FBBBCharacterAppearanceUpdateContext &Context) const
{
    const auto &Snapshot = Context.Data.Appearance.ReadCharacterAppearanceSelectionState().Snapshot;
    const auto &Display = Context.Data.Appearance.ReadCharacterAppearanceDisplayState();
    if (Context.Character.GetNetMode() == NM_DedicatedServer || Snapshot.Revision == 0
        || (Display.bApplied && Display.AppliedRevision == Snapshot.Revision))
    {
        return;
    }
    auto &Load = Context.Data.Appearance.LoadState;
    const float Now = Context.Data.External.ReadWorldState().WorldTimeSeconds;
    const bool bRetry = Display.PreparedRevision == Snapshot.Revision && !Display.bApplied
        && Display.RetryAfterTime > 0 && Display.RetryAfterTime != Load.RequestedRetryTime && Now >= Display.RetryAfterTime
        && (!Load.Handle || Load.Handle->HasLoadCompleted());
    // 请求还没结束时玩家也可能换衣服 先核对加载的是哪一版外观
    if (Load.RequestedRevision != Snapshot.Revision || bRetry)
    {
        if (Load.Handle)
        {
            Load.Handle->CancelHandle();
        }
        Load.RequestedRevision = Snapshot.Revision;
        Load.RequestedRetryTime = bRetry ? Display.RetryAfterTime : 0.0f;
        TArray<FSoftObjectPath> Paths;
        for (FName Id : Snapshot.Parts)
        {
            const auto *Entry = Context.Catalog ? Context.Catalog->FindItem(Id) : nullptr;
            if (Entry)
            {
                const auto &Unit = Entry->Appearance;
                Paths.AddUnique((Context.Config.bDarkSkin && !Unit.DarkMesh.IsNull()
                    ? Unit.DarkMesh : Unit.Mesh).ToSoftObjectPath());
            }
        }
        Load.Handle = Paths.IsEmpty() ? nullptr : UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
    }
    Context.bWaitingForResources = Load.Handle && !Load.Handle->HasLoadCompleted();
}

void FBBBCharacterAppearanceLoadProcessor::Shutdown(FBBBCharacterAppearanceUpdateContext &Context) const
{
    auto &Load = Context.Data.Appearance.LoadState;
    if (Load.Handle)
    {
        Load.Handle->CancelHandle();
    }
    Load.Handle.Reset();
    Load.RequestedRevision = 0;
    Load.RequestedRetryTime = 0.0f;
}
