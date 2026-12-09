#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TopdownLearnHealthDisplay.generated.h"

class UBorder;
class UTextBlock;
class ATopdownLearnCharacter;

UCLASS()
class UTopdownLearnHealthDisplay : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FHealthDisplayTest;
#endif

	void RefreshHealth();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> HealthPanel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HealthText;

	TWeakObjectPtr<ATopdownLearnCharacter> DisplayedCharacter;
	float DisplayedHealth = 0.0f;
	float DisplayedMaxHealth = 0.0f;
};
