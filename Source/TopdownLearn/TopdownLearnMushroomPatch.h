#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "TopdownLearnMushroomPatch.generated.h"

class UStaticMeshComponent;
class UTopdownLearnInventory;
enum class EMushroomPickupResult : uint8;

UCLASS()
class ATopdownLearnMushroomPatch : public AActor
{
	GENERATED_BODY()

public:
	ATopdownLearnMushroomPatch();
	bool HasNearbyMushroom(const APawn* Pawn) const;
	EMushroomPickupResult HarvestNearby(APawn* Pawn, UTopdownLearnInventory* Inventory);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FMushroomPatchTest;
#endif

	static constexpr int32 MushroomCount = 3;
	static constexpr float HarvestDistance = 180.0f;
	static constexpr float HarvestHeight = 150.0f;

	void ScheduleGrowth(int32 Index);
	void Grow(int32 Index);
	int32 FindNearbyMushroom(const APawn* Pawn) const;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Stems;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Caps;

	FTimerHandle GrowthTimers[MushroomCount];
	bool bGrown[MushroomCount] = { false, false, false };
};
