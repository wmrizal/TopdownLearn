// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "TopdownLearnDamagePoint.h"

#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "TopdownLearnCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDamagePointTest, "TopdownLearn.DamagePoint.OverlapTiming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDamagePointTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper TestWorld;
	if (!TestWorld.CreateTestWorld(EWorldType::Game) || !TestWorld.BeginPlayInTestWorld())
	{
		TestWorld.ForwardErrorMessages(this);
		return false;
	}

	UWorld* World = TestWorld.GetTestWorld();
	UClass* CharacterClass = LoadClass<ATopdownLearnCharacter>(nullptr,
		TEXT("/Game/TopDown/Blueprints/BP_TopDownCharacter.BP_TopDownCharacter_C"));
	ATopdownLearnDamagePoint* Point = World->SpawnActor<ATopdownLearnDamagePoint>(FVector::ZeroVector, FRotator::ZeroRotator);
	ATopdownLearnCharacter* Character = CharacterClass
		? World->SpawnActor<ATopdownLearnCharacter>(CharacterClass, FVector(500.0f, 0.0f, 0.0f), FRotator::ZeroRotator)
		: nullptr;
	if (!TestNotNull(TEXT("Damage point spawned"), Point) || !TestNotNull(TEXT("Character spawned"), Character))
	{
		return false;
	}
	Character->GetCharacterMovement()->DisableMovement();
	const float InitialHealth = Character->GetHealth();
	auto Advance = [&TestWorld](int32 Steps)
	{
		for (int32 Index = 0; Index < Steps; ++Index)
		{
			TestWorld.TickTestWorld(0.1f);
		}
	};

	Character->SetActorLocation(FVector::ZeroVector);
	TestEqual(TEXT("Damage immediately on entry"), Character->GetHealth(), InitialHealth - 10.0f);
	Advance(19);
	TestEqual(TEXT("No additional damage before two seconds"), Character->GetHealth(), InitialHealth - 10.0f);
	Advance(2);
	TestEqual(TEXT("Damage after two seconds"), Character->GetHealth(), InitialHealth - 20.0f);
	Advance(20);
	TestEqual(TEXT("Damage repeats every two seconds"), Character->GetHealth(), InitialHealth - 30.0f);

	Character->SetActorLocation(FVector(500.0f, 0.0f, 0.0f));
	Advance(30);
	TestEqual(TEXT("Leaving stops damage"), Character->GetHealth(), InitialHealth - 30.0f);
	Character->SetActorLocation(FVector::ZeroVector);
	TestEqual(TEXT("Damage immediately on return"), Character->GetHealth(), InitialHealth - 40.0f);
	Advance(19);
	TestEqual(TEXT("Returning starts a new countdown"), Character->GetHealth(), InitialHealth - 40.0f);
	Advance(2);
	TestEqual(TEXT("Damage resumes after two seconds"), Character->GetHealth(), InitialHealth - 50.0f);
	return true;
}

#endif
