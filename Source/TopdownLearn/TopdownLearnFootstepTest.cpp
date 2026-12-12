// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "TopdownLearnCharacter.h"
#include "TopdownLearnFootstepComponent.h"
#include "TopdownLearnNPC.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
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
	UTopdownLearnFootstepComponent* Footsteps = NewObject<UTopdownLearnFootstepComponent>();
	TestEqual(TEXT("All six sounds are available"), Footsteps->FootstepSounds.Num(), 6);
	TestNotNull(TEXT("Player has footsteps"), GetDefault<ATopdownLearnCharacter>()->FindComponentByClass<UTopdownLearnFootstepComponent>());
	TestNotNull(TEXT("NPC has footsteps"), GetDefault<ATopdownLearnNPC>()->FindComponentByClass<UTopdownLearnFootstepComponent>());

	bool bLifted = false;
	TestFalse(TEXT("A foot already on the ground is silent"), Footsteps->UpdateFootContact(8.0f, bLifted));
	TestFalse(TEXT("Lifting a foot is silent"), Footsteps->UpdateFootContact(20.0f, bLifted));
	TestFalse(TEXT("The foot remains lifted above the contact threshold"), Footsteps->UpdateFootContact(15.0f, bLifted));
	TestTrue(TEXT("A lifted foot triggers on contact"), Footsteps->UpdateFootContact(12.0f, bLifted));
	TestFalse(TEXT("A planted foot does not repeatedly trigger"), Footsteps->UpdateFootContact(8.0f, bLifted));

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
	NPC->GetCharacterMovement()->Velocity = FVector(200.0f, 0.0f, 0.0f);
	NPC->TickActor(0.1f, LEVELTICK_All, NPC->PrimaryActorTick);
	UAnimSingleNodeInstance* Animation = NPC->GetMesh()->GetSingleNodeInstance();
	if (!TestNotNull(TEXT("NPC walk animation instance"), Animation))
	{
		return false;
	}

	UTopdownLearnFootstepComponent* NPCFootsteps = NPC->FindComponentByClass<UTopdownLearnFootstepComponent>();
	if (!TestNotNull(TEXT("NPC footstep component"), NPCFootsteps))
	{
		return false;
	}
	FVector ContactLocation;
	bLifted = true;
	TestFalse(TEXT("No contact without a surface"), NPCFootsteps->CheckFoot(NPC->GetMesh(), TEXT("foot_l"), bLifted, ContactLocation));
	TestFalse(TEXT("Losing the surface resets the foot"), bLifted);

	AActor* Floor = TestWorld.GetTestWorld()->SpawnActor<AActor>();
	UBoxComponent* Ground = NewObject<UBoxComponent>(Floor);
	Floor->SetRootComponent(Ground);
	Ground->InitBoxExtent(FVector(1000.0f, 1000.0f, 10.0f));
	Ground->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Ground->SetCollisionResponseToAllChannels(ECR_Block);
	Ground->SetWorldLocation(FVector(0.0f, 0.0f, -10.0f));
	Ground->RegisterComponent();

	bool bLeftLifted = false;
	bool bRightLifted = false;
	TArray<float> Contacts;
	for (int32 Frame = 0; Frame < 45; ++Frame)
	{
		const float Time = Frame / 30.0f;
		Animation->SetPosition(Time, false);
		NPC->GetMesh()->TickAnimation(0.0f, false);
		NPC->GetMesh()->RefreshBoneTransforms();
		for (const TPair<FName, bool*>& Foot : { TPair<FName, bool*>(TEXT("foot_l"), &bLeftLifted), TPair<FName, bool*>(TEXT("foot_r"), &bRightLifted) })
		{
			if (NPCFootsteps->CheckFoot(NPC->GetMesh(), Foot.Key, *Foot.Value, ContactLocation))
			{
				TestTrue(TEXT("Contact is on the surface"), FMath::IsNearlyZero(ContactLocation.Z, 0.1f));
				Contacts.Add(Time);
			}
		}
	}
	TestEqual(TEXT("Four foot contacts in the NPC walk cycle"), Contacts.Num(), 4);
	if (Contacts.Num() == 4)
	{
		TestTrue(TEXT("First contact matches the right foot landing"), Contacts[0] >= 0.03f && Contacts[0] <= 0.1f);
		TestTrue(TEXT("Second contact matches the left foot landing"), Contacts[1] >= 0.4f && Contacts[1] <= 0.5f);
		TestTrue(TEXT("Third contact matches the right foot landing"), Contacts[2] >= 0.78f && Contacts[2] <= 0.87f);
		TestTrue(TEXT("Fourth contact matches the left foot landing"), Contacts[3] >= 1.15f && Contacts[3] <= 1.25f);
	}

	UAnimSequence* Jog = LoadObject<UAnimSequence>(nullptr,
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));
	if (!TestNotNull(TEXT("Player jog animation loaded"), Jog))
	{
		return false;
	}
	NPC->GetMesh()->PlayAnimation(Jog, true);
	Animation = NPC->GetMesh()->GetSingleNodeInstance();
	bLeftLifted = false;
	bRightLifted = false;
	Contacts.Reset();
	for (int32 Frame = 0; Frame < 53; ++Frame)
	{
		const float Time = Frame / 30.0f;
		Animation->SetPosition(Time, false);
		NPC->GetMesh()->TickAnimation(0.0f, false);
		NPC->GetMesh()->RefreshBoneTransforms();
		for (const TPair<FName, bool*>& Foot : { TPair<FName, bool*>(TEXT("foot_l"), &bLeftLifted), TPair<FName, bool*>(TEXT("foot_r"), &bRightLifted) })
		{
			if (NPCFootsteps->CheckFoot(NPC->GetMesh(), Foot.Key, *Foot.Value, ContactLocation))
			{
				Contacts.Add(Time);
			}
		}
	}
	TestTrue(TEXT("Player jog sample produces alternating foot contacts"), Contacts.Num() >= 5 && Contacts.Num() <= 6);
	if (!Contacts.IsEmpty())
	{
		TestTrue(TEXT("Jog contact matches the right foot landing"), Contacts[0] >= 0.2f && Contacts[0] <= 0.3f);
	}
	return true;
}

#endif
