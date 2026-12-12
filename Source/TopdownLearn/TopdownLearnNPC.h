// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TopdownLearnNPC.generated.h"

class USoundBase;
class UAnimSequence;

/** A non-player character that wanders around the navmesh. */
UCLASS()
class ATopdownLearnNPC : public ACharacter
{
	GENERATED_BODY()

public:
	ATopdownLearnNPC();

	/** Maximum distance from the spawn point for a wander target */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="NPC", meta=(ClampMin="0.0", Units="cm"))
	float WanderRadius = 1000.0f;

	/** Seconds to idle between wander moves */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="NPC", meta=(ClampMin="0.0", Units="s"))
	float IdleTime = 2.0f;

	/** Walk speed while wandering */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="NPC", meta=(ClampMin="0.0"))
	float WanderSpeed = 200.0f;

	/** Sound played when the player interacts with this NPC */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="NPC|Interaction")
	TObjectPtr<USoundBase> HelloSound;

	/** Maximum distance between the interacting pawn and the NPC */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="NPC|Interaction", meta=(ClampMin="0.0", Units="cm"))
	float InteractionDistance = 400.0f;

	/** Plays the hello sound if the interactor is close enough. Returns true on success. */
	UFUNCTION(BlueprintCallable, Category="NPC|Interaction")
	bool Interact(AActor* Interactor);

	/** Allows Blueprint code to react to interaction */
	UFUNCTION(BlueprintImplementableEvent, Category="NPC|Interaction", meta=(DisplayName="Interacted"))
	void BP_Interacted(AActor* Interactor);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, Category="NPC|Animation")
	TObjectPtr<UAnimSequence> IdleAnimation;

	UPROPERTY(EditDefaultsOnly, Category="NPC|Animation")
	TObjectPtr<UAnimSequence> WalkAnimation;

private:
	void Wander();

	FVector HomeLocation = FVector::ZeroVector;
	FTimerHandle WanderTimer;
	bool bWalkingAnimationPlaying = false;
};
