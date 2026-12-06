#include "TopdownLearnGameInstance.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TopdownLearn.h"
#include "TopdownLearnStartScreen.h"

void UTopdownLearnGameInstance::Init()
{
	Super::Init();
	FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UTopdownLearnGameInstance::OnWorldInitialized);
}

void UTopdownLearnGameInstance::Shutdown()
{
	FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);
	Super::Shutdown();
}

void UTopdownLearnGameInstance::OnWorldInitialized(const FActorsInitializedParams& Params)
{
	if (!bStartScreenShown && Params.World && Params.World->GetGameInstance() == this && Params.World->IsGameWorld())
	{
		Params.World->OnWorldBeginPlay.AddUObject(this, &UTopdownLearnGameInstance::ShowStartScreen);
	}
}

void UTopdownLearnGameInstance::ShowStartScreen()
{
	if (bStartScreenShown)
	{
		return;
	}

	APlayerController* PlayerController = GetFirstLocalPlayerController();
	if (!PlayerController)
	{
		UE_LOG(LogTopdownLearn, Warning, TEXT("Cannot show the start screen: no local player controller."));
		return;
	}

	UTopdownLearnStartScreen* StartScreen = CreateWidget<UTopdownLearnStartScreen>(PlayerController);
	if (!StartScreen)
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Failed to create the start screen."));
		return;
	}

	bStartScreenShown = true;
	StartScreen->Show();
}
