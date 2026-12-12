// Copyright Epic Games, Inc. All Rights Reserved.

#include "TopdownLearnCharacter.h"
#include "TopdownLearnFootstepComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/CameraComponent.h"
#include "Components/DecalComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/Material.h"
#include "Engine/World.h"

ATopdownLearnCharacter::ATopdownLearnCharacter()
{
	CreateDefaultSubobject<UTopdownLearnFootstepComponent>(TEXT("Footsteps"));

	// Set size for player capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// Don't rotate character to camera direction
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 640.f, 0.f);
	GetCharacterMovement()->bConstrainToPlane = true;
	GetCharacterMovement()->bSnapToPlaneAtStart = true;

	// Create the camera boom component
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));

	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->TargetArmLength = 800.f;
	CameraBoom->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));
	CameraBoom->bDoCollisionTest = false;

	// Create the camera component
	TopDownCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));

	TopDownCameraComponent->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	TopDownCameraComponent->bUsePawnControlRotation = false;

	// Activate ticking in order to update the cursor every frame.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void ATopdownLearnCharacter::BeginPlay()
{
	Super::BeginPlay();

	Health = FMath::Clamp(Health, 0.0f, MaxHealth);
	if (Health <= 0.0f)
	{
		Health = MaxHealth;
	}

	bIsDead = false;
	BP_HealthChanged();
}

void ATopdownLearnCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

}

float ATopdownLearnCharacter::ApplyDamage(float DamageAmount)
{
	if (bIsDead || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float DamageDealt = FMath::Min(Health, DamageAmount);
	Health = FMath::Max(0.0f, Health - DamageAmount);
	BP_HealthChanged();

	if (Health <= 0.0f)
	{
		bIsDead = true;
		BP_Died();
	}

	return DamageDealt;
}

void ATopdownLearnCharacter::Heal(float HealAmount)
{
	if (bIsDead || HealAmount <= 0.0f)
	{
		return;
	}

	const float PreviousHealth = Health;
	Health = FMath::Clamp(Health + HealAmount, 0.0f, MaxHealth);
	if (!FMath::IsNearlyEqual(PreviousHealth, Health))
	{
		BP_HealthChanged();
	}
}

float ATopdownLearnCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	return ApplyDamage(DamageAmount);
}
