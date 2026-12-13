#include "TopdownLearnMushroomPatch.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TopdownLearn.h"
#include "TopdownLearnInventory.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FVector MushroomOffsets[] = {
		FVector(0.0f, 0.0f, 0.0f),
		FVector(350.0f, 300.0f, 0.0f),
		FVector(600.0f, -250.0f, 0.0f)
	};
}

ATopdownLearnMushroomPatch::ATopdownLearnMushroomPatch()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/LevelPrototyping/Materials/M_FlatCol.M_FlatCol"));

	for (int32 Index = 0; Index < MushroomCount; ++Index)
	{
		UStaticMeshComponent* Stem = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Stem%d"), Index));
		Stem->SetupAttachment(RootComponent);
		Stem->SetStaticMesh(Cylinder.Object);
		Stem->SetMaterial(0, Material.Object);
		Stem->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Stem->SetCanEverAffectNavigation(false);
		Stem->SetHiddenInGame(true);
		Stems.Add(Stem);

		UStaticMeshComponent* Cap = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Cap%d"), Index));
		Cap->SetupAttachment(RootComponent);
		Cap->SetStaticMesh(Sphere.Object);
		Cap->SetMaterial(0, Material.Object);
		Cap->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Cap->SetCanEverAffectNavigation(false);
		Cap->SetHiddenInGame(true);
		Caps.Add(Cap);
	}
}

void ATopdownLearnMushroomPatch::BeginPlay()
{
	Super::BeginPlay();
	for (int32 Index = 0; Index < MushroomCount; ++Index)
	{
		if (!Stems[Index]->GetStaticMesh() || !Caps[Index]->GetStaticMesh()
			|| !Stems[Index]->GetMaterial(0) || !Caps[Index]->GetMaterial(0))
		{
			UE_LOG(LogTopdownLearn, Error, TEXT("Mushroom patch %s is missing its meshes or material."), *GetName());
			return;
		}
		UMaterialInstanceDynamic* StemMaterial = Stems[Index]->CreateDynamicMaterialInstance(0);
		UMaterialInstanceDynamic* CapMaterial = Caps[Index]->CreateDynamicMaterialInstance(0);
		if (!StemMaterial || !CapMaterial)
		{
			UE_LOG(LogTopdownLearn, Error, TEXT("Mushroom patch %s could not create its materials."), *GetName());
			return;
		}
		StemMaterial->SetVectorParameterValue(TEXT("Base Color"), FLinearColor(0.8f, 0.68f, 0.45f));
		CapMaterial->SetVectorParameterValue(TEXT("Base Color"), FLinearColor(0.65f, 0.035f, 0.02f));
		ScheduleGrowth(Index);
	}
}

void ATopdownLearnMushroomPatch::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (FTimerHandle& Timer : GrowthTimers)
	{
		GetWorldTimerManager().ClearTimer(Timer);
	}
	Super::EndPlay(EndPlayReason);
}

void ATopdownLearnMushroomPatch::ScheduleGrowth(int32 Index)
{
	FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &ATopdownLearnMushroomPatch::Grow, Index);
	GetWorldTimerManager().SetTimer(GrowthTimers[Index], Delegate, FMath::FRandRange(5.0f, 20.0f), false);
}

void ATopdownLearnMushroomPatch::Grow(int32 Index)
{
	const FVector Position = GetActorTransform().TransformPosition(MushroomOffsets[Index]);
	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MushroomGround), false, this);
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Position + FVector(0, 0, 1000), Position - FVector(0, 0, 1000), ECC_WorldStatic, QueryParams))
	{
		UE_LOG(LogTopdownLearn, Warning, TEXT("Mushroom patch %s could not find ground for slot %d; retrying."), *GetName(), Index);
		ScheduleGrowth(Index);
		return;
	}

	Stems[Index]->SetWorldLocation(Hit.ImpactPoint + FVector(0, 0, 15));
	Stems[Index]->SetWorldScale3D(FVector(0.12, 0.12, 0.3));
	Caps[Index]->SetWorldLocation(Hit.ImpactPoint + FVector(0, 0, 33));
	Caps[Index]->SetWorldScale3D(FVector(0.38, 0.38, 0.18));
	Stems[Index]->SetHiddenInGame(false);
	Caps[Index]->SetHiddenInGame(false);
	bGrown[Index] = true;
}

int32 ATopdownLearnMushroomPatch::FindNearbyMushroom(const APawn* Pawn) const
{
	if (!IsValid(Pawn))
	{
		return INDEX_NONE;
	}
	int32 Nearest = INDEX_NONE;
	float NearestDistance = FMath::Square(HarvestDistance);
	for (int32 Index = 0; Index < MushroomCount; ++Index)
	{
		const FVector Offset = Stems[Index]->GetComponentLocation() - Pawn->GetActorLocation();
		const float Distance = Offset.SizeSquared2D();
		if (bGrown[Index] && FMath::Abs(Offset.Z) <= HarvestHeight && Distance <= NearestDistance)
		{
			Nearest = Index;
			NearestDistance = Distance;
		}
	}
	return Nearest;
}

bool ATopdownLearnMushroomPatch::HasNearbyMushroom(const APawn* Pawn) const
{
	return FindNearbyMushroom(Pawn) != INDEX_NONE;
}

EMushroomPickupResult ATopdownLearnMushroomPatch::HarvestNearby(APawn* Pawn, UTopdownLearnInventory* Inventory)
{
	const int32 Index = FindNearbyMushroom(Pawn);
	if (Index == INDEX_NONE)
	{
		return EMushroomPickupResult::NoMushroom;
	}
	if (!Inventory)
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Cannot harvest mushrooms without an inventory."));
		return EMushroomPickupResult::SaveFailed;
	}
	const EMushroomPickupResult Result = Inventory->AddMushroom();
	if (Result != EMushroomPickupResult::Collected)
	{
		return Result;
	}
	bGrown[Index] = false;
	Stems[Index]->SetHiddenInGame(true);
	Caps[Index]->SetHiddenInGame(true);
	ScheduleGrowth(Index);
	return EMushroomPickupResult::Collected;
}
