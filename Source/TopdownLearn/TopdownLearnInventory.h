#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "TopdownLearnInventory.generated.h"

enum class EMushroomPickupResult : uint8
{
	NoMushroom,
	Collected,
	Full,
	SaveFailed
};

UCLASS()
class UTopdownLearnInventory : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxWeightGrams = 20000;
	static constexpr int32 MaxVolumeMilliliters = 1000000;
	static constexpr int32 MushroomWeightGrams = 100;
	static constexpr int32 MushroomVolumeMilliliters = 50;

	static UTopdownLearnInventory* LoadOrCreate(const FString& SlotName);
	EMushroomPickupResult AddMushroom();
	int32 GetMushroomCount() const { return MushroomCount; }
	int32 GetWeightGrams() const { return MushroomCount * MushroomWeightGrams; }
	int32 GetVolumeMilliliters() const { return MushroomCount * MushroomVolumeMilliliters; }

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FMushroomPatchTest;
#endif

	UPROPERTY(SaveGame)
	int32 MushroomCount = 0;

	FString SaveSlotName;
};
