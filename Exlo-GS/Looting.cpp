#include "pch.h"
#include "Looting.h"
#include "Utils.h"

void Looting::SetupLDSForPackage(TArray<FFortItemEntry>& LootDrops, SDK::FName Package, int i, FName TierGroup, int WorldLevel) {
	xvector<FFortLootPackageData*> LPGroups;
	for (auto const& Val : LPGroupsAll)
	{
		if (!Val)
			continue;

		if (Val->LootPackageID != Package)
			continue;
		if (i != -1 && Val->LootPackageCategory != i)
			continue;
		if (WorldLevel >= 0) {
			if (Val->MaxWorldLevel >= 0 && WorldLevel > Val->MaxWorldLevel)
				continue;
			if (Val->MinWorldLevel >= 0 && WorldLevel < Val->MinWorldLevel)
				continue;
		}
		LPGroups.push_back(Val);
	}
	if (LPGroups.size() == 0)
		return;

	auto LootPackage = PickWeighted(LPGroups, [](float Total) { return ((float)rand() / 32767.f) * Total; });
	if (!LootPackage)
		return;
	if (LootPackage->LootPackageCall.Num() > 1)
	{
		for (int i = 0; i < LootPackage->Count; i++)
			SetupLDSForPackage(LootDrops, UKismetStringLibrary::Conv_StringToName(LootPackage->LootPackageCall), 0, TierGroup);

		return;
	}

	auto ItemDefinition = LootPackage->ItemDefinition->Cast<UFortWorldItemDefinition>();
	if (!ItemDefinition)
		return;
	bool found = false;
	for (auto& LootDrop : LootDrops) {
		if (LootDrop.ItemDefinition == ItemDefinition) {
			LootDrop.Count += LootPackage->Count;
			if (LootDrop.Count > ItemDefinition->MaxStackSize) {
				auto OGCount = LootDrop.Count;
				LootDrop.Count = (int32)ItemDefinition->MaxStackSize;

				if (Inventory::GetQuickbar(LootDrop.ItemDefinition) == EFortQuickBars::Secondary) LootDrops.Add(*Inventory::MakeItemEntry(ItemDefinition, OGCount - ItemDefinition->MaxStackSize, std::clamp(Inventory::GetLevel(ItemDefinition->LootLevelData), ItemDefinition->MinLevel, ItemDefinition->MaxLevel)));
			}
			if (Inventory::GetQuickbar(LootDrop.ItemDefinition) == EFortQuickBars::Secondary) found = true;
		}
	}

	if (!found && LootPackage->Count > 0)
		LootDrops.Add(*Inventory::MakeItemEntry(ItemDefinition, LootPackage->Count, std::clamp(Inventory::GetLevel(ItemDefinition->LootLevelData), ItemDefinition->MinLevel, ItemDefinition->MaxLevel)));
}

TArray<FFortItemEntry> Looting::ChooseLootForContainer(FName TierGroup, int LootTier, int WorldLevel) {
	xvector<FFortLootTierData*> TierDataGroups;
	for (auto const& Val : TierDataAllGroups) {
		if (Val->TierGroup == TierGroup && (LootTier == -1 ? true : LootTier == Val->LootTier)) TierDataGroups.push_back(Val);
	}
	auto LootTierData = PickWeighted(TierDataGroups, [](float Total) { return ((float)rand() / 32767.f) * Total; });
	if (!LootTierData)
		return {};
	float DropCount = 0;
	if (LootTierData->NumLootPackageDrops > 0) {
		DropCount = LootTierData->NumLootPackageDrops < 1 ? 1 : (float)((int)((LootTierData->NumLootPackageDrops * 2) - .5f) >> 1);
		if (LootTierData->NumLootPackageDrops > 1) {
			float idk = LootTierData->NumLootPackageDrops - DropCount;
			if (idk > 0.0000099999997f)
				DropCount += idk >= ((float)rand() / 32767);
		}
	}

	float AmountOfLootDrops = 0;
	float MinLootDrops = 0;

	for (auto& Min : LootTierData->LootPackageCategoryMinArray)
		AmountOfLootDrops += Min;

	int SumWeights = 0;

	for (int i = 0; i < LootTierData->LootPackageCategoryWeightArray.Num(); ++i)
		if (LootTierData->LootPackageCategoryWeightArray[i] > 0 && LootTierData->LootPackageCategoryMaxArray[i] != 0)
			SumWeights += LootTierData->LootPackageCategoryWeightArray[i];

	while (SumWeights > 0)
	{
		AmountOfLootDrops++;

		if (AmountOfLootDrops >= LootTierData->NumLootPackageDrops) {
			AmountOfLootDrops = AmountOfLootDrops;
			break;
		}

		SumWeights--;
	}

	if (!AmountOfLootDrops)
		AmountOfLootDrops = AmountOfLootDrops;
	TArray<FFortItemEntry> LootDrops;

	for (int i = 0; i < AmountOfLootDrops && i < LootTierData->LootPackageCategoryMinArray.Num(); i++)
		for (int j = 0; j < LootTierData->LootPackageCategoryMinArray[i] && LootTierData->LootPackageCategoryMinArray[i] >= 1; j++)
			SetupLDSForPackage(LootDrops, LootTierData->LootPackage, i, TierGroup, WorldLevel);

	return LootDrops;
}

void Looting::SpawnLoot(FName& TierGroup, FVector Loc)
{
	auto& RealTierGroup = TierGroup;
	if (RealTierGroup == UKismetStringLibrary::Conv_StringToName(L"Loot_Treasure"))
		RealTierGroup = UKismetStringLibrary::Conv_StringToName(L"Loot_AthenaTreasure");
	else if (RealTierGroup == UKismetStringLibrary::Conv_StringToName(L"Loot_Ammo"))
		RealTierGroup = UKismetStringLibrary::Conv_StringToName(L"Loot_AthenaAmmoLarge");

	for (auto& LootDrop : ChooseLootForContainer(RealTierGroup))
	{
		Inventory::SpawnPickup2(Loc, LootDrop);
	}
}

void Looting::SpawnFloorLootForContainer(UBlueprintGeneratedClass* ContainerType)
{
	TArray<AActor*> Containers;
	UGameplayStatics::GetAllActorsOfClass(UWorld::GetWorld(), ContainerType, &Containers);

	for (auto* Actor : Containers)
	{
		auto* BuildingContainer = static_cast<ABuildingContainer*>(Actor);

		SpawnLoot(
			BuildingContainer->SearchLootTierGroup,
			BuildingContainer->K2_GetActorLocation()
			+ BuildingContainer->GetActorForwardVector() * BuildingContainer->LootSpawnLocation_Athena.X
			+ BuildingContainer->GetActorRightVector() * BuildingContainer->LootSpawnLocation_Athena.Y
			+ BuildingContainer->GetActorUpVector() * BuildingContainer->LootSpawnLocation_Athena.Z
		);

		BuildingContainer->K2_DestroyActor();
	}

	Containers.Free();
}

void Looting::hkServerAttemptInteract(UFortControllerComponent_Interaction* InteractionComponent, AActor* ReceivingActor, UPrimitiveComponent* InteractComponent, ETInteractionType InteractType, UObject* OptionalObjectData)
{
	if (!InteractionComponent || !ReceivingActor)
		return oServerAttemptInteract(InteractionComponent, ReceivingActor, InteractComponent, InteractType, OptionalObjectData);

	AFortPlayerControllerAthena* PlayerController = (AFortPlayerControllerAthena*)InteractionComponent->GetOwner();
	//	AFortPlayerControllerAthena* PlayerController = reinterpret_cast<AFortPlayerControllerAthena*>(InteractionComponent->GetOwner());
	if (!PlayerController)
		return;

	AFortPlayerStateAthena* PlayerState = reinterpret_cast<AFortPlayerStateAthena*>(PlayerController->PlayerState);
	if (!PlayerState)
		return;

	ABuildingContainer* Container = reinterpret_cast<ABuildingContainer*>(ReceivingActor);
	FVector SpawnLoc = ReceivingActor->K2_GetActorLocation() + ReceivingActor->GetActorRightVector() * 70.f + FVector{ 0, 0, 50 };
	static auto VMClass = UObject::FindClassFast("B_Athena_VendingMachine_C");
	static auto DoVendDeath = VMClass->GetFunction("B_Athena_VendingMachine_C", "DoVendDeath");

	if (ReceivingActor->IsA(ABuildingContainer::StaticClass()))
	{
		Looting::SpawnLoot(Container->SearchLootTierGroup, Container->K2_GetActorLocation() + Container->GetActorRightVector() * 70.f + FVector{ 0, 0, 50 });

		Container->bAlreadySearched = true;
		Container->OnRep_bAlreadySearched();
		Container->SearchBounceData.SearchAnimationCount++;
		Container->BounceContainer();
	}
	else if (ReceivingActor->IsA(AFortAthenaVehicle::StaticClass()))
	{
		if (PlayerController->MyFortPawn->IsInVehicle())
		{
			auto Vehicle = PlayerController->MyFortPawn->GetVehicle();
			if (Vehicle)
			{
				int SeatIdx = PlayerController->MyFortPawn->GetVehicleSeatIndex();
				auto WeaponComp = Vehicle->GetSeatWeaponComponent(SeatIdx);
				if (WeaponComp)
				{
					if (WeaponComp->WeaponSeatDefinitions.IsValidIndex(SeatIdx))
					{
						auto& Def = WeaponComp->WeaponSeatDefinitions[SeatIdx];
						if (Def.VehicleWeapon && Def.SeatIndex == SeatIdx)
						{
							GiveItem(PlayerController, Def.VehicleWeapon, 1, 99999);
							FFortItemEntry* Entry = FindEntry(PlayerController, Def.VehicleWeapon); // BAD
							if (Entry)
							{
								//PC->ServerExecuteInventoryItem(Entry->ItemGuid); // ClientEquipItem or else crash thanks

							}
						}
					}
				}
			}
		}
	}

	return oServerAttemptInteract(InteractionComponent, ReceivingActor, InteractComponent, InteractType, OptionalObjectData);
}

bool Looting::PickLootDrops(UObject* Object, FFrame& Stack, bool* Ret) {
	UObject* WorldContextObject;
	FName TierGroupName;
	int32 WorldLevel;
	int32 ForcedLootTier;

	Stack.StepCompiledIn(&WorldContextObject);
	auto& OutLootToDrop = Stack.StepCompiledInRef<TArray<FFortItemEntry>>();
	Stack.StepCompiledIn(&TierGroupName);
	Stack.StepCompiledIn(&WorldLevel);
	Stack.StepCompiledIn(&ForcedLootTier);
	Stack.IncrementCode();

	auto LootDrops = ChooseLootForContainer(TierGroupName, ForcedLootTier, WorldLevel);
	for (auto& LootDrop : LootDrops)
		OutLootToDrop.Add(LootDrop);
	return *Ret = true;
}

AFortPickup* Looting::SpawnPickup(UObject* Object, FFrame& Stack, AFortPickup** Ret) {
	UFortWorldItemDefinition* ItemDefinition;
	int32 NumberToSpawn;
	AFortPawn* TriggeringPawn;
	FVector Position;
	FVector Direction;
	Stack.StepCompiledIn(&ItemDefinition);
	Stack.StepCompiledIn(&NumberToSpawn);
	Stack.StepCompiledIn(&TriggeringPawn);
	Stack.StepCompiledIn(&Position);
	Stack.StepCompiledIn(&Direction);
	Stack.IncrementCode();

	auto Pickup = Inventory::SpawnPickup2(Position, ItemDefinition, NumberToSpawn, ItemDefinition->IsA<UFortWeaponItemDefinition>() ? Inventory::GetStats((UFortWeaponItemDefinition*)ItemDefinition)->ClipSize : 0, EFortPickupSourceTypeFlag::Other, EFortPickupSpawnSource::SupplyDrop);
	return *Ret = Pickup;
}

AFortPickup* Looting::K2_SpawnPickupInWorld(UObject* Object, FFrame& Stack, AFortPickup** Ret) {
	class UObject* WorldContextObject;
	class UFortWorldItemDefinition* ItemDefinition;
	int32 NumberToSpawn;
	FVector Position;
	FVector Direction;
	int32 OverrideMaxStackCount;
	bool bToss;
	bool bRandomRotation;
	bool bBlockedFromAutoPickup;
	int32 PickupInstigatorHandle;
	EFortPickupSourceTypeFlag SourceType;
	EFortPickupSpawnSource Source;
	class AFortPlayerController* OptionalOwnerPC;
	bool bPickupOnlyRelevantToOwner;

	Stack.StepCompiledIn(&WorldContextObject);
	Stack.StepCompiledIn(&ItemDefinition);
	Stack.StepCompiledIn(&NumberToSpawn);
	Stack.StepCompiledIn(&Position);
	Stack.StepCompiledIn(&Direction);
	Stack.StepCompiledIn(&OverrideMaxStackCount);
	Stack.StepCompiledIn(&bToss);
	Stack.StepCompiledIn(&bRandomRotation);
	Stack.StepCompiledIn(&bBlockedFromAutoPickup);
	Stack.StepCompiledIn(&PickupInstigatorHandle);
	Stack.StepCompiledIn(&SourceType);
	Stack.StepCompiledIn(&Source);
	Stack.StepCompiledIn(&OptionalOwnerPC);
	Stack.StepCompiledIn(&bPickupOnlyRelevantToOwner);
	Stack.IncrementCode();

	auto Pickup = Inventory::SpawnPickup2(Position, ItemDefinition, NumberToSpawn, 0, SourceType, Source, OptionalOwnerPC ? OptionalOwnerPC->MyFortPawn : nullptr, bToss);
	return *Ret = Pickup;
}

void Looting::Setup() {
	Utils::Virtual<UFortControllerComponent_Interaction>(0x80, hkServerAttemptInteract, (void**)&oServerAttemptInteract);
	/*Utils::Exec(TEXT("/Script/FortniteGame.FortControllerComponent_Interaction.ServerAttemptInteract"), ServerOnAttemptInteract);*/
	Utils::Exec(TEXT("/Script/FortniteGame.FortKismetLibrary.PickLootDrops"), PickLootDrops);
	Utils::Exec(TEXT("/Script/FortniteGame.FortAthenaSupplyDrop.SpawnPickup"), SpawnPickup);
	Utils::Exec(TEXT("/Script/FortniteGame.FortKismetLibrary.K2_SpawnPickupInWorld"), K2_SpawnPickupInWorld);
}
