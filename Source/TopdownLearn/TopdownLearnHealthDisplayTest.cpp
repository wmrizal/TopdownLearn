#if WITH_DEV_AUTOMATION_TESTS

#include "TopdownLearnHealthDisplay.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "TopdownLearnCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHealthDisplayTest, "TopdownLearn.HealthDisplay.LiveHealth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHealthDisplayTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper TestWorld;
	if (!TestWorld.CreateTestWorld(EWorldType::Game) || !TestWorld.BeginPlayInTestWorld())
	{
		TestWorld.ForwardErrorMessages(this);
		return false;
	}

	UWorld* World = TestWorld.GetTestWorld();
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
	if (!TestNotNull(TEXT("Player controller spawned"), Controller))
	{
		return false;
	}
	Controller->SetPlayer(LocalPlayer);
	UTopdownLearnHealthDisplay* Display = CreateWidget<UTopdownLearnHealthDisplay>(Controller);
	UClass* CharacterClass = LoadClass<ATopdownLearnCharacter>(nullptr,
		TEXT("/Game/TopDown/Blueprints/BP_TopDownCharacter.BP_TopDownCharacter_C"));
	ATopdownLearnCharacter* Character = CharacterClass
		? World->SpawnActor<ATopdownLearnCharacter>(CharacterClass, FVector::ZeroVector, FRotator::ZeroRotator)
		: nullptr;
	if (!TestNotNull(TEXT("Health display created"), Display) || !TestNotNull(TEXT("Character spawned"), Character))
	{
		return false;
	}

	UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(Display->HealthPanel->Slot);
	if (!TestNotNull(TEXT("Health panel has a canvas slot"), Slot))
	{
		return false;
	}
	TestEqual(TEXT("Panel is anchored at the top right"), Slot->GetAnchors().Minimum, FVector2D(1.0f, 0.0f));
	TestEqual(TEXT("Panel aligns to its right edge"), Slot->GetAlignment(), FVector2D(1.0f, 0.0f));
	TestTrue(TEXT("Health display does not intercept input"), Display->GetVisibility() == ESlateVisibility::HitTestInvisible);

	Display->RefreshHealth();
	TestTrue(TEXT("Panel is hidden without a character"), Display->HealthPanel->GetVisibility() == ESlateVisibility::Hidden);
	Controller->Possess(Character);
	Display->RefreshHealth();
	TestEqual(TEXT("Initial health"), Display->HealthText->GetText().ToString(), FString(TEXT("Health: 100 / 100")));
	Character->ApplyDamage(10.0f);
	Display->RefreshHealth();
	TestEqual(TEXT("Damage updates health"), Display->HealthText->GetText().ToString(), FString(TEXT("Health: 90 / 100")));
	Character->Heal(5.0f);
	Character->MaxHealth = 120.0f;
	Display->RefreshHealth();
	TestEqual(TEXT("Healing and maximum health update the display"), Display->HealthText->GetText().ToString(), FString(TEXT("Health: 95 / 120")));
	Controller->UnPossess();
	Display->RefreshHealth();
	TestTrue(TEXT("Panel hides after unpossession"), Display->HealthPanel->GetVisibility() == ESlateVisibility::Hidden);
	return true;
}

#endif
