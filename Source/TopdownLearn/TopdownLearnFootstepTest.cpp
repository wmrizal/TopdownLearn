// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "TopdownLearnCharacter.h"
#include "TopdownLearnFootstepComponent.h"
#include "TopdownLearnFootstepNotify.h"
#include "TopdownLearnNPC.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFootstepCadenceTest, "TopdownLearn.Footsteps.Cadence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFootstepCadenceTest::RunTest(const FString& Parameters)
{
	UTopdownLearnFootstepComponent* Defaults = GetMutableDefault<UTopdownLearnFootstepComponent>();
	TestEqual(TEXT("All six sounds are available"), Defaults->FootstepSounds.Num(), 6);
	TestFalse(TEXT("Footsteps do not tick each frame"), Defaults->PrimaryComponentTick.bCanEverTick);
	TestNotNull(TEXT("Player has footsteps"), GetDefault<ATopdownLearnCharacter>()->FindComponentByClass<UTopdownLearnFootstepComponent>());
	TestNotNull(TEXT("NPC has footsteps"), GetDefault<ATopdownLearnNPC>()->FindComponentByClass<UTopdownLearnFootstepComponent>());

	UBlendSpace* Blend = LoadObject<UBlendSpace>(nullptr,
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/BS_Idle_Walk_Run.BS_Idle_Walk_Run"));
	if (!TestNotNull(TEXT("Player blend space loaded"), Blend))
	{
		return false;
	}
	TestEqual(TEXT("Only the highest-weighted animation fires notifies"), Blend->NotifyTriggerMode.GetValue(), ENotifyTriggerMode::HighestWeightedAnimation);
	TSet<UAnimSequence*> CheckedAnimations;
	for (const FBlendSample& Sample : Blend->GetBlendSamples())
	{
		UAnimSequence* Animation = Sample.Animation;
		if (!Animation || CheckedAnimations.Contains(Animation) || Animation->GetName().Contains(TEXT("Idle")))
		{
			continue;
		}
		CheckedAnimations.Add(Animation);
		TArray<FName> Feet;
		for (const FAnimNotifyEvent& Event : Animation->Notifies)
		{
			if (const UTopdownLearnFootstepNotify* Notify = Cast<UTopdownLearnFootstepNotify>(Event.Notify))
			{
				Feet.Add(Notify->FootBone);
			}
		}
		TestTrue(FString::Printf(TEXT("%s has footfall notifies"), *Animation->GetName()), Feet.Num() >= 4);
		for (int32 Index = 0; Index < Feet.Num(); ++Index)
		{
			TestTrue(FString::Printf(TEXT("%s alternates valid feet"), *Animation->GetName()),
				(Feet[Index] == TEXT("foot_l") || Feet[Index] == TEXT("foot_r"))
				&& Feet[Index] != Feet[(Index + 1) % Feet.Num()]);
		}
	}
	TestEqual(TEXT("All 16 walk and jog sequences have been checked"), CheckedAnimations.Num(), 16);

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
	UTopdownLearnFootstepComponent* Footsteps = NPC->FindComponentByClass<UTopdownLearnFootstepComponent>();
	if (!TestNotNull(TEXT("NPC footstep component"), Footsteps))
	{
		return false;
	}
	NPC->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	NPC->GetCharacterMovement()->Velocity = FVector(200.0f, 0.0f, 0.0f);
	NPC->TickActor(0.1f, LEVELTICK_All, NPC->PrimaryActorTick);
	UAnimSingleNodeInstance* Animation = NPC->GetMesh()->GetSingleNodeInstance();
	if (!TestNotNull(TEXT("NPC walk animation instance"), Animation))
	{
		return false;
	}
	Animation->SetPosition(0.0f, false);
	Animation->SetPosition(0.11f, true);
	TestTrue(TEXT("Walk animation footfall plays a sound"), Footsteps->PreviousSoundIndex != INDEX_NONE);
	const int32 FirstSound = Footsteps->PreviousSoundIndex;
	Animation->SetPosition(0.0f, false);
	Animation->SetPosition(0.11f, true);
	TestEqual(TEXT("Closely spaced duplicate notifies are suppressed"), Footsteps->PreviousSoundIndex, FirstSound);

	Footsteps->LastFootstepTime = -1.0;
	NPC->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	Animation->SetPosition(0.0f, false);
	Animation->SetPosition(0.11f, true);
	TestEqual(TEXT("Stationary characters are silent"), Footsteps->LastFootstepTime, -1.0);
	NPC->GetCharacterMovement()->Velocity = FVector(200.0f, 0.0f, 0.0f);
	NPC->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Animation->SetPosition(0.0f, false);
	Animation->SetPosition(0.11f, true);
	TestEqual(TEXT("Airborne characters are silent"), Footsteps->LastFootstepTime, -1.0);

	NPC->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	NPC->GetMesh()->PlayAnimation(Blend, true);
	Animation = NPC->GetMesh()->GetSingleNodeInstance();
	Animation->SetBlendSpacePosition(FVector(0.0f, 450.0f, 0.0f));
	int32 BlendedFootsteps = 0;
	for (int32 Frame = 0; Frame < 90; ++Frame)
	{
		Footsteps->PreviousSoundIndex = INDEX_NONE;
		Footsteps->LastFootstepTime = -1.0;
		NPC->GetMesh()->TickAnimation(1.0f / 30.0f, false);
		NPC->GetMesh()->RefreshBoneTransforms();
		Animation->DispatchQueuedAnimEvents();
		if (Footsteps->PreviousSoundIndex != INDEX_NONE)
		{
			++BlendedFootsteps;
		}
	}
	TestTrue(TEXT("Walk/jog blend dispatches a plausible number of footsteps"),
		BlendedFootsteps >= 3 && BlendedFootsteps <= 12);
	return true;
}

#endif
