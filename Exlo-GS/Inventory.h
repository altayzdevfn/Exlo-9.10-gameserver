#pragma once
#include "pch.h"

class Inventory
{
public:
	static UFortWorldItem* CreateItem(AFortInventory*, UFortItemDefinition*, int32 = 1, int32 = 0);
	static int GetLevel(const FDataTableCategoryHandle&);
	static UFortWorldItem* GetWorldItem(AFortInventory*, FGuid&);

	static FFortItemEntry* GetItemEntry(AFortInventory*, FGuid&);
	static FFortItemEntry* GetItemEntry(AFortInventory*, UFortItemDefinition*);
	static FFortItemEntry* GetItemEntry(AFortInventory*, UClass*);

	static FFortRangedWeaponStats* GetStats(UFortWeaponItemDefinition*);

	static FFortItemEntry* MakeItemEntry(UFortItemDefinition*, int32, int32);

	static AFortPickupAthena* SpawnPickup(FVector, FFortItemEntry*, int32, AFortPlayerPawn*, EFortPickupSourceTypeFlag, EFortPickupSpawnSource);
	static AFortPickupAthena* SpawnPickup(FVector, UFortItemDefinition*, int32, AFortPlayerPawn*, EFortPickupSourceTypeFlag, EFortPickupSpawnSource);

	static AFortPickupAthena* SpawnPickup2(FVector, FFortItemEntry&, EFortPickupSourceTypeFlag SourceTypeFlag = EFortPickupSourceTypeFlag::Tossed, EFortPickupSpawnSource SpawnSource = EFortPickupSpawnSource::Unset, AFortPlayerPawn* Pawn = nullptr, int OverrideCount = -1, bool Toss = true, bool RandomRotation = true, bool bCombine = true);
	static AFortPickupAthena* SpawnPickup2(FVector, UFortItemDefinition*, int, int, EFortPickupSourceTypeFlag SourceTypeFlag = EFortPickupSourceTypeFlag::Tossed, EFortPickupSpawnSource SpawnSource = EFortPickupSpawnSource::Unset, AFortPlayerPawn* Pawn = nullptr, bool Toss = true);
	static EFortQuickBars GetQuickbar(UFortItemDefinition*);

	static void UpdateEntry(AFortInventory*, FFortItemEntry*);
	static void RemoveItem(AFortInventory*, FGuid&);
private:
	static void SetLoadedAmmo(UFortWorldItem*, int32);
	static bool RemoveInventoryItem(IInterface*, FGuid&, int32, bool);
public:
	static void Setup();
};

inline void TriggerInventoryUpdate(AFortPlayerControllerAthena* PC, FFortItemEntry* Entry)
{
	if (!PC) return;
	PC->WorldInventory->bRequiresLocalUpdate = true;
	PC->WorldInventory->HandleInventoryLocalUpdate();

	return Entry ? PC->WorldInventory->Inventory.MarkItemDirty(*Entry) : PC->WorldInventory->Inventory.MarkArrayDirty();
}

inline UFortWorldItem* GiveItem(AFortPlayerControllerAthena* PC, UFortItemDefinition* Def, int Count = 1, int LoadedAmmo = 0, int Level = 0, bool ShowPickupNoti = true)
{
	if (!PC || !Def) return nullptr;
	UFortWorldItem* Item = (UFortWorldItem*)Def->CreateTemporaryItemInstanceBP(Count, Level);
	Item->SetOwningControllerForTemporaryItem(PC);
	Item->ItemEntry.LoadedAmmo = LoadedAmmo;


	if ((Def->IsA<UFortAmmoItemDefinition>() || Def->IsA<UFortResourceItemDefinition>()) && ShowPickupNoti) {
		FFortItemEntryStateValue Value{};
		Value.IntValue = 1;
		Value.StateType = EFortItemEntryState::ShouldShowItemToast;
		Item->ItemEntry.StateValues.Add(Value);
	}

	auto IE = PC->WorldInventory->Inventory.ReplicatedEntries.Add(Item->ItemEntry);
	auto II = PC->WorldInventory->Inventory.ItemInstances.Add(Item);


	TriggerInventoryUpdate(PC, &Item->ItemEntry);
	return Item;
}

inline UFortWorldItem* GiveItem(AFortPlayerControllerAthena* PC, FFortItemEntry entry, int Count = -1, bool ShowPickupNoti = true)
{
	if (Count == -1) Count = entry.Count;
	return GiveItem(PC, entry.ItemDefinition, Count, entry.LoadedAmmo, entry.Level, ShowPickupNoti);
}

inline FFortItemEntry* FindEntry(AFortPlayerController* PC, UFortItemDefinition* Def)
{
	for (size_t i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemDefinition == Def)
			return &PC->WorldInventory->Inventory.ReplicatedEntries[i];
	}
	return nullptr;
}

inline FFortItemEntry* FindEntry(AFortPlayerController* PC, FGuid& Guid)
{
	for (size_t i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemGuid == Guid)
			return &PC->WorldInventory->Inventory.ReplicatedEntries[i];
	}
	return nullptr;
}