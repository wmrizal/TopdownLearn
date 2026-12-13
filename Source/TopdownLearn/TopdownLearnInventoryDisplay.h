#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TopdownLearnInventoryDisplay.generated.h"

class UTextBlock;

UCLASS()
class UTopdownLearnInventoryDisplay : public UUserWidget
{
	GENERATED_BODY()

public:
	void Toggle();

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> InventoryText;
};
