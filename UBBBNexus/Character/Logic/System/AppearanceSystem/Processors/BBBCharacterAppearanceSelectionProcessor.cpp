#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/Processors/BBBCharacterAppearanceSelectionProcessor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/AppearanceSystem/DomainData/Context/BBBCharacterAppearanceUpdateContext.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Wearable/Catalog/BBBWearableCatalog.h"

void FBBBCharacterAppearanceSelectionProcessor::Update(FBBBCharacterAppearanceUpdateContext &Context) const
{
    auto &Domain = Context.Data.Appearance;
    auto &Snapshot = Domain.SelectionState.Snapshot;
    auto &Pending = Domain.InputState.PendingSelections;
    if (Context.bIsMirror)
    {
        for (auto &Fact : Pending)
        {
            if (Fact.Revision > Snapshot.Revision)
            {
                Snapshot = MoveTemp(Fact);
            }
        }
        Pending.Reset();
        return;
    }
    Pending.Reset();
    const auto &Inventory = Context.Data.Item.ReadCharacterItemInventoryState();
    if (Inventory.WearSlots.Num() != FBBBCharacterItemConfig::WearSlots.Num()
        || (Snapshot.Revision && Domain.SelectionState.InventoryRevision == Inventory.Revision))
    {
        return;
    }
    Domain.SelectionState.InventoryRevision = Inventory.Revision;
    FBBBCharacterAppearanceSnapshot Next;
    Next.bShowHair = Context.Config.Hair != nullptr;
    Next.bShowBeard = Context.Config.Beard != nullptr;
    for (int32 Index = 0; Index < Inventory.WearSlots.Num(); ++Index)
    {
        const auto *Definition = Inventory.Slots[Inventory.BackpackSlotCount + Index].Definition.Get();
        const auto *Entry = Definition && Context.Catalog ? Context.Catalog->FindItem(Definition->ItemId) : nullptr;
        FName &Id = Next.Parts.AddDefaulted_GetRef();
        if (!Entry)
        {
            continue;
        }
        const auto &Unit = Entry->Appearance;
        const bool bLowerHood = !Unit.HoodDown.IsNone() && !Next.Parts[0].IsNone();
        Id = bLowerHood ? Unit.HoodDown : Definition->ItemId;
        Next.bShowHair &= !Unit.bCoversHair;
        Next.bShowBeard &= !Unit.bCoversBeard;
    }
    if (Next.Parts != Snapshot.Parts || Next.bShowHair != Snapshot.bShowHair || Next.bShowBeard != Snapshot.bShowBeard)
    {
        Next.Revision = Snapshot.Revision + 1;
        Snapshot = MoveTemp(Next);
    }
}
