#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "TopdownLearnGameInstance.generated.h"

struct FActorsInitializedParams;

UCLASS()
class UTopdownLearnGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

private:
	void OnWorldInitialized(const FActorsInitializedParams& Params);
	void ShowStartScreen();

	bool bStartScreenShown = false;
};
