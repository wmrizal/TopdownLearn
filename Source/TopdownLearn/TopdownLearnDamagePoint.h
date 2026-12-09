// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TopdownLearnDamagePoint.generated.h"

class ATopdownLearnCharacter;
class USphereComponent;
class UStaticMeshComponent;

/** A marker that damages characters while they remain within its range. */
UCLASS()
class ATopdownLearnDamagePoint : public AActor
{
	GENERATED_BODY()

public:
	ATopdownLearnDamagePoint();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category="Damage")
	TObjectPtr<USphereComponent> InteractionArea;

	UPROPERTY(VisibleAnywhere, Category="Damage")
	TObjectPtr<UStaticMeshComponent> Marker;

	UPROPERTY(EditAnywhere, Category="Damage", meta=(ClampMin="0.0"))
	float DamageAmount = 10.0f;

private:
	UFUNCTION()
	void OnAreaBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnAreaEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex);

	void DamageCharacter(TWeakObjectPtr<ATopdownLearnCharacter> Character);

	TMap<TWeakObjectPtr<ATopdownLearnCharacter>, FTimerHandle> DamageTimers;
};
