#pragma once
#include "pch.h"
#include "Inventory.h"
#include "Utils.h"

class Looting {
public:
	static inline xvector<FFortLootTierData*> TierDataAllGroups;
	static inline xvector<FFortLootPackageData*> LPGroupsAll;
public:
	DefHookOg(__int64, PostUpdate, ABuildingContainer*, uint32, __int64);
public:
	static void SpawnLoot(FName&, FVector);
	static void SpawnFloorLootForContainer(UBlueprintGeneratedClass*);
public:
	static inline void (*oServerAttemptInteract)(UFortControllerComponent_Interaction* InteractionComponent, AActor* ReceivingActor, UPrimitiveComponent* InteractComponent, ETInteractionType InteractType, UObject* OptionalObjectData);
	static void hkServerAttemptInteract(UFortControllerComponent_Interaction* InteractionComponent, AActor* ReceivingActor, UPrimitiveComponent* InteractComponent, ETInteractionType InteractType, UObject* OptionalObjectData);
	static void SetupLDSForPackage(TArray<FFortItemEntry>&, SDK::FName, int, FName, int WorldLevel = ((AFortGameStateAthena*)UWorld::GetWorld()->GameState)->WorldLevel);
	template <typename T>
	static T* PickWeighted(xvector<T*>& Map, float (*RandFunc)(float), bool bCheckZero = true) {
		float TotalWeight = std::accumulate(Map.begin(), Map.end(), 0.0f, [&](float acc, T*& p) { return acc + p->Weight; });
		float RandomNumber = RandFunc(TotalWeight);

		for (auto& Element : Map)
		{
			float Weight = Element->Weight;
			if (bCheckZero && Weight == 0)
				continue;

			if (RandomNumber <= Weight) return Element;

			RandomNumber -= Weight;
		}

		return nullptr;
	}
public:
	static TArray<FFortItemEntry> ChooseLootForContainer(FName, int = -1, int = ((AFortGameStateAthena*)UWorld::GetWorld()->GameState)->WorldLevel);
public:
	static bool PickLootDrops(UObject*, FFrame&, bool*);
	static AFortPickup* SpawnPickup(UObject*, FFrame&, AFortPickup**);
	static AFortPickup* K2_SpawnPickupInWorld(UObject*, FFrame&, AFortPickup**);
	static void Setup();
};