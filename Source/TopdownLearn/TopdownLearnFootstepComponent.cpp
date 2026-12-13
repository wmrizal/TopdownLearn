// Copyright Epic Games, Inc. All Rights Reserved.

#include "TopdownLearnFootstepComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "TopdownLearn.h"
#include "UObject/ConstructorHelpers.h"

UTopdownLearnFootstepComponent::UTopdownLearnFootstepComponent()
{
	FootstepAttenuation = CreateDefaultSubobject<USoundAttenuation>(TEXT("FootstepAttenuation"));
	FootstepAttenuation->Attenuation.bSpatialize = true;
	FootstepAttenuation->Attenuation.StereoSpread = 100.0f;
	FootstepAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	FootstepAttenuation->Attenuation.AttenuationShapeExtents = FVector(300.0f, 300.0f, 300.0f);
	FootstepAttenuation->Attenuation.FalloffDistance = 2400.0f;

	for (int32 Index = 1; Index <= 6; ++Index)
	{
		const FString Path = FString::Printf(TEXT("/Game/Sounds/step%d.step%d"), Index, Index);
		ConstructorHelpers::FObjectFinder<USoundBase> Sound(*Path);
		if (Sound.Succeeded())
		{
			FootstepSounds.Add(Sound.Object);
		}
	}
}

void UTopdownLearnFootstepComponent::BeginPlay()
{
	Super::BeginPlay();

	if (FootstepSounds.IsEmpty())
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("%s has no footstep sounds"), *GetNameSafe(GetOwner()));
	}
}

void UTopdownLearnFootstepComponent::HandleFootstep(USkeletalMeshComponent* Mesh, FName FootBone)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || Character->GetMesh() != Mesh)
	{
		return;
	}
	if (!Mesh->DoesSocketExist(FootBone))
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("%s has no footstep bone %s"), *GetNameSafe(Character), *FootBone.ToString());
		return;
	}
	if (FootstepSounds.IsEmpty() || !Character->GetCharacterMovement()->IsMovingOnGround()
		|| Character->GetVelocity().SizeSquared2D() <= FMath::Square(3.0f))
	{
		return;
	}

	const double CurrentTime = GetWorld()->GetTimeSeconds();
	// Blend-space sample changes can trigger near-duplicate footfalls.
	if (LastFootstepTime >= 0.0 && CurrentTime - LastFootstepTime < 0.12)
	{
		return;
	}
	LastFootstepTime = CurrentTime;
	int32 SoundIndex = FMath::RandRange(0, FootstepSounds.Num() - 1);
	if (FootstepSounds.Num() > 1 && SoundIndex == PreviousSoundIndex)
	{
		SoundIndex = (SoundIndex + FMath::RandRange(1, FootstepSounds.Num() - 1)) % FootstepSounds.Num();
	}
	PreviousSoundIndex = SoundIndex;
	UGameplayStatics::PlaySoundAtLocation(
		this,
		FootstepSounds[SoundIndex],
		Mesh->GetSocketLocation(FootBone),
		FRotator::ZeroRotator,
		1.0f,
		1.0f,
		0.0f,
		FootstepAttenuation);
}
