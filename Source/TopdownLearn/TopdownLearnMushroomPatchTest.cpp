#if WITH_DEV_AUTOMATION_TESTS

#include "TopdownLearnMushroomPatch.h"
#include "TopdownLearnHarvestDisplay.h"
#include "TopdownLearnGameInstance.h"
#include "TopdownLearnInventory.h"
#include "TopdownLearnInventoryDisplay.h"

#include "Components/BoxComponent.h"
#include "Components/Button.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMushroomPatchTest, "TopdownLearn.Mushrooms.GrowthAndHarvest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMushroomPatchTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper TestWorld;
	if (!TestWorld.CreateTestWorld(EWorldType::Game) || !TestWorld.BeginPlayInTestWorld())
	{
		TestWorld.ForwardErrorMessages(this);
		return false;
	}

	UWorld* World = TestWorld.GetTestWorld();
	const FString TestSlot = FString::Printf(TEXT("MushroomTest_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UTopdownLearnGameInstance* GameInstance = NewObject<UTopdownLearnGameInstance>(GEngine);
	GameInstance->Inventory = UTopdownLearnInventory::LoadOrCreate(TestSlot);
	World->SetGameInstance(GameInstance);
	UTopdownLearnInventory* Inventory = GameInstance->GetInventory();
	if (!TestNotNull(TEXT("Inventory created"), Inventory))
	{
		return false;
	}
	AActor* Ground = World->SpawnActor<AActor>();
	UBoxComponent* GroundCollision = NewObject<UBoxComponent>(Ground);
	Ground->SetRootComponent(GroundCollision);
	GroundCollision->SetBoxExtent(FVector(2000.0f, 2000.0f, 50.0f));
	GroundCollision->SetCollisionObjectType(ECC_WorldStatic);
	GroundCollision->SetCollisionResponseToAllChannels(ECR_Block);
	GroundCollision->RegisterComponent();
	Ground->SetActorLocation(FVector(0, 0, -50));

	ATopdownLearnMushroomPatch* Patch = World->SpawnActor<ATopdownLearnMushroomPatch>();
	APawn* Pawn = World->SpawnActor<APawn>();
	if (!TestNotNull(TEXT("Mushroom patch spawned"), Patch) || !TestNotNull(TEXT("Pawn spawned"), Pawn))
	{
		return false;
	}
	USceneComponent* PawnRoot = NewObject<USceneComponent>(Pawn);
	Pawn->SetRootComponent(PawnRoot);
	PawnRoot->RegisterComponent();
	for (int32 Index = 0; Index < Patch->MushroomCount; ++Index)
	{
		TestFalse(TEXT("Initially absent"), Patch->bGrown[Index]);
		const float Remaining = World->GetTimerManager().GetTimerRemaining(Patch->GrowthTimers[Index]);
		TestTrue(TEXT("Initial delay is between 5 and 20 seconds"), Remaining >= 5.0f && Remaining <= 20.0f);
	}

	for (int32 Step = 0; Step < 201; ++Step)
	{
		TestWorld.TickTestWorld(0.1f);
	}
	for (int32 Index = 0; Index < Patch->MushroomCount; ++Index)
	{
		TestTrue(TEXT("All three mushrooms grow"), Patch->bGrown[Index]);
	}

	Pawn->SetActorLocation(FVector(2000, 0, 0));
	TestTrue(TEXT("Cannot harvest from far away"), Patch->HarvestNearby(Pawn, Inventory) == EMushroomPickupResult::NoMushroom);
	Pawn->SetActorLocation(Patch->Stems[0]->GetComponentLocation());
	TestTrue(TEXT("Nearby mushroom is harvestable"), Patch->HasNearbyMushroom(Pawn));
	TestTrue(TEXT("Harvest removes one mushroom"), Patch->HarvestNearby(Pawn, Inventory) == EMushroomPickupResult::Collected);
	TestEqual(TEXT("Harvest adds one mushroom"), Inventory->GetMushroomCount(), 1);
	UTopdownLearnInventory* Reloaded = UTopdownLearnInventory::LoadOrCreate(TestSlot);
	if (!TestNotNull(TEXT("Saved inventory reloads"), Reloaded))
	{
		return false;
	}
	TestEqual(TEXT("Mushroom count persists"), Reloaded->GetMushroomCount(), 1);
	TestFalse(TEXT("Harvested mushroom is absent"), Patch->bGrown[0]);
	TestTrue(TEXT("Cannot harvest the absent mushroom"), Patch->HarvestNearby(Pawn, Inventory) == EMushroomPickupResult::NoMushroom);
	const float Remaining = World->GetTimerManager().GetTimerRemaining(Patch->GrowthTimers[0]);
	TestTrue(TEXT("Regrowth delay is between 5 and 20 seconds"), Remaining >= 5.0f && Remaining <= 20.0f);
	TestTrue(TEXT("Other mushrooms remain"), Patch->bGrown[1] && Patch->bGrown[2]);
	for (int32 Step = 0; Step < 201; ++Step)
	{
		TestWorld.TickTestWorld(0.1f);
	}
	TestTrue(TEXT("Harvested mushroom regrows"), Patch->bGrown[0]);

	APlayerController* Controller = World->SpawnActor<APlayerController>();
	ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
	if (!TestNotNull(TEXT("Generic player controller spawned"), Controller))
	{
		return false;
	}
	Controller->SetPlayer(LocalPlayer);
	Controller->Possess(Pawn);
	UTopdownLearnHarvestDisplay* Display = CreateWidget<UTopdownLearnHarvestDisplay>(Controller);
	if (!TestNotNull(TEXT("Harvest display created"), Display))
	{
		return false;
	}
	Pawn->SetActorLocation(FVector(2000, 0, 0));
	Display->Refresh();
	TestTrue(TEXT("Harvest button is hidden when far away"), Display->HarvestButton->GetVisibility() == ESlateVisibility::Hidden);
	Pawn->SetActorLocation(Patch->Stems[0]->GetComponentLocation());
	Display->Refresh();
	TestTrue(TEXT("Harvest button appears near a mushroom with a generic controller"), Display->HarvestButton->GetVisibility() == ESlateVisibility::Visible);
	Display->HarvestButton->OnClicked.Broadcast();
	TestFalse(TEXT("Button harvests the nearby mushroom"), Patch->bGrown[0]);
	TestEqual(TEXT("Button adds a mushroom"), Inventory->GetMushroomCount(), 2);
	TestTrue(TEXT("Harvest button hides after harvesting"), Display->HarvestButton->GetVisibility() == ESlateVisibility::Hidden);

	UTopdownLearnInventoryDisplay* InventoryDisplay = CreateWidget<UTopdownLearnInventoryDisplay>(Controller);
	if (!TestNotNull(TEXT("Inventory page created"), InventoryDisplay))
	{
		return false;
	}
	InventoryDisplay->Toggle();
	TestTrue(TEXT("Inventory page opens"), InventoryDisplay->GetVisibility() == ESlateVisibility::Visible);
	InventoryDisplay->Toggle();
	TestTrue(TEXT("Inventory page closes"), InventoryDisplay->GetVisibility() == ESlateVisibility::Hidden);

	Inventory->MushroomCount = 199;
	Pawn->SetActorLocation(Patch->Stems[1]->GetComponentLocation());
	TestTrue(TEXT("Pickup at weight limit succeeds"), Patch->HarvestNearby(Pawn, Inventory) == EMushroomPickupResult::Collected);
	TestEqual(TEXT("Weight limit is 20 kg"), Inventory->GetWeightGrams(), 20000);
	TestEqual(TEXT("200 mushrooms use 10 liters"), Inventory->GetVolumeMilliliters(), 10000);
	Pawn->SetActorLocation(Patch->Stems[2]->GetComponentLocation());
	TestTrue(TEXT("Pickup beyond weight limit fails"), Patch->HarvestNearby(Pawn, Inventory) == EMushroomPickupResult::Full);
	TestTrue(TEXT("Full inventory leaves mushroom growing"), Patch->bGrown[2]);
	Reloaded = UTopdownLearnInventory::LoadOrCreate(TestSlot);
	if (TestNotNull(TEXT("Full inventory reloads"), Reloaded))
	{
		TestEqual(TEXT("Full count persists"), Reloaded->GetMushroomCount(), 200);
	}
	TestTrue(TEXT("Test save deleted"), UGameplayStatics::DeleteGameInSlot(TestSlot, 0));
	return true;
}

#endif
