// Copyright Epic Games, Inc. All Rights Reserved.

#include "TopdownLearnDamagePoint.h"

#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "TopdownLearnCharacter.h"
#include "UObject/ConstructorHelpers.h"

ATopdownLearnDamagePoint::ATopdownLearnDamagePoint()
{
	InteractionArea = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionArea"));
	RootComponent = InteractionArea;
	InteractionArea->InitSphereRadius(120.0f);
	InteractionArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionArea->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionArea->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractionArea->OnComponentBeginOverlap.AddDynamic(this, &ATopdownLearnDamagePoint::OnAreaBeginOverlap);
	InteractionArea->OnComponentEndOverlap.AddDynamic(this, &ATopdownLearnDamagePoint::OnAreaEndOverlap);

	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	Marker->SetupAttachment(RootComponent);
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetCanEverAffectNavigation(false);
	Marker->SetRelativeScale3D(FVector(1.4f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Marker->SetStaticMesh(SphereMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MarkerMaterial(TEXT("/Game/TopDown/MI_DamagePoint.MI_DamagePoint"));
	if (MarkerMaterial.Succeeded())
	{
		Marker->SetMaterial(0, MarkerMaterial.Object);
	}
}

void ATopdownLearnDamagePoint::OnAreaBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ATopdownLearnCharacter* Character = Cast<ATopdownLearnCharacter>(OtherActor);
	if (!Character || OtherComponent != Character->GetCapsuleComponent() || DamageTimers.Contains(Character))
	{
		return;
	}

	FTimerHandle& Timer = DamageTimers.Add(Character);
	GetWorldTimerManager().SetTimer(Timer,
		FTimerDelegate::CreateUObject(this, &ATopdownLearnDamagePoint::DamageCharacter, TWeakObjectPtr<ATopdownLearnCharacter>(Character)),
		2.0f, true);
	DamageCharacter(Character);
}

void ATopdownLearnDamagePoint::OnAreaEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex)
{
	ATopdownLearnCharacter* Character = Cast<ATopdownLearnCharacter>(OtherActor);
	if (Character && OtherComponent == Character->GetCapsuleComponent())
	{
		if (FTimerHandle* Timer = DamageTimers.Find(Character))
		{
			GetWorldTimerManager().ClearTimer(*Timer);
			DamageTimers.Remove(Character);
		}
	}
}

void ATopdownLearnDamagePoint::DamageCharacter(TWeakObjectPtr<ATopdownLearnCharacter> Character)
{
	if (ATopdownLearnCharacter* Target = Character.Get())
	{
		Target->ApplyDamage(DamageAmount);
	}
	else if (FTimerHandle* Timer = DamageTimers.Find(Character))
	{
		GetWorldTimerManager().ClearTimer(*Timer);
		DamageTimers.Remove(Character);
	}
}

void ATopdownLearnDamagePoint::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (TPair<TWeakObjectPtr<ATopdownLearnCharacter>, FTimerHandle>& Entry : DamageTimers)
	{
		GetWorldTimerManager().ClearTimer(Entry.Value);
	}
	DamageTimers.Empty();
	Super::EndPlay(EndPlayReason);
}
