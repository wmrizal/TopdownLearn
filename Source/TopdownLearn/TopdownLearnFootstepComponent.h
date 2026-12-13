// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TopdownLearnFootstepComponent.generated.h"

class USoundBase;
class USkeletalMeshComponent;

UCLASS(ClassGroup=(Audio))
class UTopdownLearnFootstepComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTopdownLearnFootstepComponent();

	virtual void BeginPlay() override;

	void HandleFootstep(USkeletalMeshComponent* Mesh, FName FootBone);

private:
	UPROPERTY(EditDefaultsOnly, Category="Footsteps")
	TArray<TObjectPtr<USoundBase>> FootstepSounds;

	int32 PreviousSoundIndex = INDEX_NONE;
	double LastFootstepTime = -1.0;

#if WITH_DEV_AUTOMATION_TESTS
	friend class FFootstepCadenceTest;
#endif
};
