#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "InputCoreTypes.h"
#include "TopdownLearnGameInstance.generated.h"

struct FActorsInitializedParams;
class APlayerController;
class UInputComponent;
class USoundBase;
class UTopdownLearnInventory;

UCLASS()
class UTopdownLearnGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;
	UTopdownLearnInventory* GetInventory() const { return Inventory; }

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FMushroomPatchTest;
#endif

	void OnWorldInitialized(const FActorsInitializedParams& Params);
	void ShowStartScreen();
	void SelectCompletionPoint(bool bTouch);
	void SelectCompletionPointMouse();
	void SelectCompletionPointTouch(ETouchIndex::Type FingerIndex, FVector Location);
	void CheckCompletionPoint();

	/** Sound played when the C++ start screen is dismissed. Set in DefaultGame.ini. */
	UPROPERTY(Config, EditAnywhere, Category="Start Screen|Audio")
	TSoftObjectPtr<USoundBase> StartScreenExitSound;

	bool bStartScreenShown = false;
	UPROPERTY(Transient)
	TObjectPtr<UTopdownLearnInventory> Inventory;
	UPROPERTY(Transient)
	TObjectPtr<UInputComponent> CompletionInput;
	TWeakObjectPtr<APlayerController> CompletionController;
	TWeakObjectPtr<AActor> PendingCompletionPoint;
	FTimerHandle CompletionCheckTimer;
};
