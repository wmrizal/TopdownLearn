// Copyright Epic Games, Inc. All Rights Reserved.

#include "TopdownLearnNPC.h"
#include "TopdownLearnFootstepComponent.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "TopdownLearn.h"

ATopdownLearnNPC::ATopdownLearnNPC()
{
	CreateDefaultSubobject<UTopdownLearnFootstepComponent>(TEXT("Footsteps"));

	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UAnimSequence> IdleAsset(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkAsset(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
	IdleAnimation = IdleAsset.Object;
	WalkAnimation = WalkAsset.Object;

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);

	// Make the NPC clickable by the cursor trace
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void ATopdownLearnNPC::BeginPlay()
{
	Super::BeginPlay();

	HomeLocation = GetActorLocation();
	GetCharacterMovement()->MaxWalkSpeed = WanderSpeed;

	if (IdleAnimation && WalkAnimation)
	{
		GetMesh()->PlayAnimation(IdleAnimation, true);
	}
	else
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("%s is missing an idle or walk animation"), *GetNameSafe(this));
		SetActorTickEnabled(false);
	}

	GetWorldTimerManager().SetTimer(WanderTimer, this, &ATopdownLearnNPC::Wander, FMath::Max(IdleTime, 0.1f), true, 0.5f);
}

void ATopdownLearnNPC::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const bool bIsWalking = GetVelocity().SizeSquared2D() > FMath::Square(3.0f);
	if (bIsWalking != bWalkingAnimationPlaying)
	{
		bWalkingAnimationPlaying = bIsWalking;
		GetMesh()->PlayAnimation(bIsWalking ? WalkAnimation : IdleAnimation, true);
	}
}

void ATopdownLearnNPC::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(WanderTimer);
	Super::EndPlay(EndPlayReason);
}

bool ATopdownLearnNPC::Interact(AActor* Interactor)
{
	if (!Interactor || FVector::Dist(Interactor->GetActorLocation(), GetActorLocation()) > InteractionDistance)
	{
		return false;
	}

	if (HelloSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, HelloSound, GetActorLocation());
	}

	BP_Interacted(Interactor);
	return true;
}

void ATopdownLearnNPC::Wander()
{
	AAIController* AIController = Cast<AAIController>(GetController());
	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!AIController || !NavSys)
	{
		return;
	}

	// Only pick a new target once the previous move has finished
	if (AIController->GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		return;
	}

	FNavLocation Target;
	if (NavSys->GetRandomReachablePointInRadius(HomeLocation, WanderRadius, Target))
	{
		AIController->MoveToLocation(Target.Location, 50.0f);
	}
}
