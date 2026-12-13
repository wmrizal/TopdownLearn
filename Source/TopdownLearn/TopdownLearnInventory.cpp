#include "TopdownLearnInventory.h"

#include "Kismet/GameplayStatics.h"
#include "TopdownLearn.h"

UTopdownLearnInventory* UTopdownLearnInventory::LoadOrCreate(const FString& SlotName)
{
	UTopdownLearnInventory* Inventory = nullptr;
	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		Inventory = Cast<UTopdownLearnInventory>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
		if (!Inventory || Inventory->MushroomCount < 0
			|| Inventory->MushroomCount > MaxWeightGrams / MushroomWeightGrams
			|| Inventory->MushroomCount > MaxVolumeMilliliters / MushroomVolumeMilliliters)
		{
			UE_LOG(LogTopdownLearn, Error, TEXT("Cannot load inventory from save slot '%s'; existing save will not be overwritten."), *SlotName);
			return nullptr;
		}
	}
	else
	{
		Inventory = Cast<UTopdownLearnInventory>(UGameplayStatics::CreateSaveGameObject(StaticClass()));
		if (!Inventory)
		{
			UE_LOG(LogTopdownLearn, Error, TEXT("Cannot create inventory for save slot '%s'."), *SlotName);
			return nullptr;
		}
	}
	Inventory->SaveSlotName = SlotName;
	return Inventory;
}

EMushroomPickupResult UTopdownLearnInventory::AddMushroom()
{
	if (GetWeightGrams() + MushroomWeightGrams > MaxWeightGrams
		|| GetVolumeMilliliters() + MushroomVolumeMilliliters > MaxVolumeMilliliters)
	{
		return EMushroomPickupResult::Full;
	}
	++MushroomCount;
	if (!UGameplayStatics::SaveGameToSlot(this, SaveSlotName, 0))
	{
		--MushroomCount;
		UE_LOG(LogTopdownLearn, Error, TEXT("Cannot save mushroom inventory to slot '%s'."), *SaveSlotName);
		return EMushroomPickupResult::SaveFailed;
	}
	return EMushroomPickupResult::Collected;
}
