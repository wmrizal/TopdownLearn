#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TopdownLearnHarvestDisplay.generated.h"

class UButton;
class UTextBlock;

UCLASS()
class UTopdownLearnHarvestDisplay : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void Harvest();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FMushroomPatchTest;
#endif

	void Refresh();
	void ClearMessage();

	UPROPERTY(Transient)
	TObjectPtr<UButton> HarvestButton;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Message;

	FTimerHandle MessageTimer;
};
