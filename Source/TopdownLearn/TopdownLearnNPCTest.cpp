// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "TopdownLearnNPC.h"

#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNPCMovementAnimationTest, "TopdownLearn.NPC.MovementAnimation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNPCMovementAnimationTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper TestWorld;
	if (!TestWorld.CreateTestWorld(EWorldType::Game) || !TestWorld.BeginPlayInTestWorld())
	{
		TestWorld.ForwardErrorMessages(this);
		return false;
	}

	USkeletalMesh* Mannequin = LoadObject<USkeletalMesh>(nullptr,
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	ATopdownLearnNPC* NPC = TestWorld.GetTestWorld()->SpawnActorDeferred<ATopdownLearnNPC>(
		ATopdownLearnNPC::StaticClass(), FTransform::Identity);
	if (!TestNotNull(TEXT("Mannequin loaded"), Mannequin) || !TestNotNull(TEXT("NPC spawned"), NPC))
	{
		return false;
	}
	NPC->GetMesh()->SetSkeletalMesh(Mannequin);
	UGameplayStatics::FinishSpawningActor(NPC, FTransform::Identity);

	UAnimSingleNodeInstance* AnimInstance = NPC->GetMesh()->GetSingleNodeInstance();
	if (!TestNotNull(TEXT("NPC uses native single-node animation"), AnimInstance))
	{
		return false;
	}
	UAnimationAsset* Idle = AnimInstance->GetCurrentAsset();
	TestNotNull(TEXT("Idle animation plays initially"), Idle);

	NPC->GetCharacterMovement()->Velocity = FVector(200.0f, 0.0f, 0.0f);
	NPC->TickActor(0.1f, LEVELTICK_All, NPC->PrimaryActorTick);
	UAnimationAsset* Walk = AnimInstance->GetCurrentAsset();
	TestNotNull(TEXT("Walk animation plays while moving"), Walk);
	TestTrue(TEXT("Walk animation differs from idle"), Walk != Idle);

	NPC->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	NPC->TickActor(0.1f, LEVELTICK_All, NPC->PrimaryActorTick);
	TestTrue(TEXT("Idle animation resumes after stopping"), AnimInstance->GetCurrentAsset() == Idle);
	return true;
}

#endif
