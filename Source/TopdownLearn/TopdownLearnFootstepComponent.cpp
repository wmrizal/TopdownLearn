// Copyright Epic Games, Inc. All Rights Reserved.

#include "TopdownLearnFootstepComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TopdownLearn.h"
#include "UObject/ConstructorHelpers.h"

UTopdownLearnFootstepComponent::UTopdownLearnFootstepComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;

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

	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	if (!Character || !Mesh || !Mesh->DoesSocketExist(TEXT("foot_l")) || !Mesh->DoesSocketExist(TEXT("foot_r")))
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("%s needs a character mesh with foot_l and foot_r bones for footsteps"), *GetNameSafe(GetOwner()));
		SetComponentTickEnabled(false);
	}
	else if (FootstepSounds.IsEmpty())
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("%s has no footstep sounds"), *GetNameSafe(GetOwner()));
		SetComponentTickEnabled(false);
	}
	else
	{
		AddTickPrerequisiteComponent(Mesh);
	}
}

void UTopdownLearnFootstepComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Footstep component requires a character owner"));
		SetComponentTickEnabled(false);
		return;
	}

	if (!Character->GetCharacterMovement()->IsMovingOnGround() || Character->GetVelocity().SizeSquared2D() <= FMath::Square(3.0f))
	{
		bLeftFootLifted = false;
		bRightFootLifted = false;
		return;
	}

	USkeletalMeshComponent* Mesh = Character->GetMesh();
	FVector ContactLocation;
	if (CheckFoot(Mesh, TEXT("foot_l"), bLeftFootLifted, ContactLocation))
	{
		PlayFootstep(ContactLocation);
	}
	if (CheckFoot(Mesh, TEXT("foot_r"), bRightFootLifted, ContactLocation))
	{
		PlayFootstep(ContactLocation);
	}
}

bool UTopdownLearnFootstepComponent::CheckFoot(USkeletalMeshComponent* Mesh, FName BoneName, bool& bFootLifted, FVector& ContactLocation)
{
	const FVector FootLocation = Mesh->GetSocketLocation(BoneName);
	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(FootstepGround), false, GetOwner());
	const FVector TraceStart = FootLocation + FVector(0.0, 0.0, 10.0);
	const FVector TraceEnd = FootLocation - FVector(0.0, 0.0, 160.0);
	if (!GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		bFootLifted = false;
		return false;
	}

	if (UpdateFootContact(FootLocation.Z - Hit.ImpactPoint.Z, bFootLifted))
	{
		ContactLocation = Hit.ImpactPoint;
		return true;
	}
	return false;
}

void UTopdownLearnFootstepComponent::PlayFootstep(const FVector& Location)
{
	int32 SoundIndex = FMath::RandRange(0, FootstepSounds.Num() - 1);
	if (FootstepSounds.Num() > 1 && SoundIndex == PreviousSoundIndex)
	{
		SoundIndex = (SoundIndex + FMath::RandRange(1, FootstepSounds.Num() - 1)) % FootstepSounds.Num();
	}
	PreviousSoundIndex = SoundIndex;
	UGameplayStatics::PlaySoundAtLocation(this, FootstepSounds[SoundIndex], Location);
}

bool UTopdownLearnFootstepComponent::UpdateFootContact(float HeightAboveGround, bool& bFootLifted) const
{
	if (HeightAboveGround >= FMath::Max(LiftHeight, ContactHeight))
	{
		bFootLifted = true;
	}
	else if (bFootLifted && HeightAboveGround <= ContactHeight)
	{
		bFootLifted = false;
		return true;
	}
	return false;
}
