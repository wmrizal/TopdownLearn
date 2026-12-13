#include "TopdownLearnGameInstance.h"

#include "Engine/World.h"
#include "Components/PrimitiveComponent.h"
#include "Components/InputComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "TopdownLearn.h"
#include "TopdownLearnHealthDisplay.h"
#include "TopdownLearnHarvestDisplay.h"
#include "TopdownLearnInventory.h"
#include "TopdownLearnInventoryDisplay.h"
#include "TopdownLearnStartScreen.h"
#include "Sound/SoundBase.h"

namespace
{
	const FName CompletionPointTag(TEXT("GameCompletionPoint"));
	constexpr float CompletionDistance = 180.0f;

	void ConfigureCompletionPoint(AActor* Point)
	{
		TArray<UPrimitiveComponent*> Components;
		Point->GetComponents<UPrimitiveComponent>(Components);
		if (Components.IsEmpty())
		{
			UE_LOG(LogTopdownLearn, Error, TEXT("Completion point '%s' has no primitive components."), *Point->GetName());
			return;
		}

		for (UPrimitiveComponent* Component : Components)
		{
			Component->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Component->SetCollisionResponseToAllChannels(ECR_Ignore);
			Component->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			Component->SetCanEverAffectNavigation(false);
		}
	}
}

void UTopdownLearnGameInstance::Init()
{
	Super::Init();
	Inventory = UTopdownLearnInventory::LoadOrCreate(TEXT("PlayerInventory"));
	FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UTopdownLearnGameInstance::OnWorldInitialized);
}

void UTopdownLearnGameInstance::Shutdown()
{
	FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);
	Super::Shutdown();
}

void UTopdownLearnGameInstance::OnWorldInitialized(const FActorsInitializedParams& Params)
{
	if (Params.World && Params.World->GetGameInstance() == this && Params.World->IsGameWorld())
	{
		Params.World->OnWorldBeginPlay.AddUObject(this, &UTopdownLearnGameInstance::ShowStartScreen);
	}
}

void UTopdownLearnGameInstance::ShowStartScreen()
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(CompletionPointTag))
		{
			ConfigureCompletionPoint(*It);
		}
	}

	APlayerController* PlayerController = GetFirstLocalPlayerController();
	if (!PlayerController)
	{
		UE_LOG(LogTopdownLearn, Warning, TEXT("Cannot show the start screen: no local player controller."));
		return;
	}

	UTopdownLearnHealthDisplay* HealthDisplay = CreateWidget<UTopdownLearnHealthDisplay>(PlayerController);
	if (!HealthDisplay)
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Failed to create the health display."));
	}
	else if (!HealthDisplay->AddToPlayerScreen())
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Failed to add the health display to the player screen."));
	}

	CompletionInput = NewObject<UInputComponent>(PlayerController, TEXT("CompletionInput"));
	if (!CompletionInput)
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Failed to create completion input component."));
		return;
	}
	CompletionInput->RegisterComponent();
	CompletionInput->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &UTopdownLearnGameInstance::SelectCompletionPointMouse).bConsumeInput = false;
	CompletionInput->BindTouch(IE_Pressed, this, &UTopdownLearnGameInstance::SelectCompletionPointTouch).bConsumeInput = false;
	UTopdownLearnHarvestDisplay* HarvestDisplay = CreateWidget<UTopdownLearnHarvestDisplay>(PlayerController);
	if (!HarvestDisplay || !HarvestDisplay->AddToPlayerScreen())
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Failed to create the mushroom harvest display."));
	}
	else
	{
		CompletionInput->BindKey(EKeys::E, IE_Pressed, HarvestDisplay, &UTopdownLearnHarvestDisplay::Harvest);
	}
	UTopdownLearnInventoryDisplay* InventoryDisplay = CreateWidget<UTopdownLearnInventoryDisplay>(PlayerController);
	if (!InventoryDisplay || !InventoryDisplay->AddToPlayerScreen())
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Failed to create the inventory display."));
	}
	else
	{
		CompletionInput->BindKey(EKeys::I, IE_Pressed, InventoryDisplay, &UTopdownLearnInventoryDisplay::Toggle);
	}
	PlayerController->PushInputComponent(CompletionInput);

	if (bStartScreenShown)
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		PlayerController->SetInputMode(InputMode);
		return;
	}

	UTopdownLearnStartScreen* StartScreen = CreateWidget<UTopdownLearnStartScreen>(PlayerController);
	if (!StartScreen)
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Failed to create the start screen."));
		return;
	}

	if (!StartScreenExitSound.IsNull())
	{
		StartScreen->ExitSound = StartScreenExitSound.LoadSynchronous();
		if (!StartScreen->ExitSound)
		{
			UE_LOG(LogTopdownLearn, Warning, TEXT("Could not load start screen exit sound '%s'."),
				*StartScreenExitSound.ToString());
		}
	}

	bStartScreenShown = true;
	StartScreen->Show();
}

void UTopdownLearnGameInstance::SelectCompletionPointMouse()
{
	SelectCompletionPoint(false);
}

void UTopdownLearnGameInstance::SelectCompletionPointTouch(ETouchIndex::Type FingerIndex, FVector Location)
{
	if (FingerIndex == ETouchIndex::Touch1)
	{
		SelectCompletionPoint(true);
	}
}

void UTopdownLearnGameInstance::SelectCompletionPoint(bool bTouch)
{
	GetWorld()->GetTimerManager().ClearTimer(CompletionCheckTimer);
	PendingCompletionPoint.Reset();
	CompletionController.Reset();

	APlayerController* PlayerController = GetFirstLocalPlayerController();
	if (!PlayerController || !PlayerController->IsLocalPlayerController())
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Cannot select a completion point without a local player controller."));
		return;
	}

	FHitResult Hit;
	const bool bHit = bTouch
		? PlayerController->GetHitResultUnderFinger(ETouchIndex::Touch1, ECC_Visibility, true, Hit)
		: PlayerController->GetHitResultUnderCursor(ECC_Visibility, true, Hit);
	AActor* Point = bHit ? Hit.GetActor() : nullptr;
	if (!Point || !Point->ActorHasTag(CompletionPointTag))
	{
		return;
	}

	ConfigureCompletionPoint(Point);
	PendingCompletionPoint = Point;
	CompletionController = PlayerController;
	GetWorld()->GetTimerManager().SetTimer(CompletionCheckTimer, this, &UTopdownLearnGameInstance::CheckCompletionPoint, 0.1f, true);
}

void UTopdownLearnGameInstance::CheckCompletionPoint()
{
	APlayerController* PlayerController = CompletionController.Get();
	AActor* Point = PendingCompletionPoint.Get();
	APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!Point || !Pawn)
	{
		GetWorld()->GetTimerManager().ClearTimer(CompletionCheckTimer);
		PendingCompletionPoint.Reset();
		CompletionController.Reset();
		return;
	}

	const FVector Offset = Point->GetActorLocation() - Pawn->GetActorLocation();
	if (Offset.SizeSquared2D() > FMath::Square(CompletionDistance) || FMath::Abs(Offset.Z) > 150.0f)
	{
		return;
	}

	GetWorld()->GetTimerManager().ClearTimer(CompletionCheckTimer);
	PendingCompletionPoint.Reset();
	CompletionController.Reset();
	UTopdownLearnStartScreen* CompleteScreen = CreateWidget<UTopdownLearnStartScreen>(PlayerController);
	if (!CompleteScreen)
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Failed to create the game complete screen."));
		return;
	}

	PlayerController->StopMovement();
	CompleteScreen->ShowGameComplete();
}
