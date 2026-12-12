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
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	bool UpdateFootContact(float HeightAboveGround, bool& bFootLifted) const;
	bool CheckFoot(USkeletalMeshComponent* Mesh, FName BoneName, bool& bFootLifted, FVector& ContactLocation);
	void PlayFootstep(const FVector& Location);

	UPROPERTY(EditDefaultsOnly, Category="Footsteps")
	TArray<TObjectPtr<USoundBase>> FootstepSounds;

	UPROPERTY(EditDefaultsOnly, Category="Footsteps", meta=(ClampMin="0.0", Units="cm"))
	float ContactHeight = 13.0f;

	UPROPERTY(EditDefaultsOnly, Category="Footsteps", meta=(ClampMin="0.0", Units="cm"))
	float LiftHeight = 18.0f;

	bool bLeftFootLifted = false;
	bool bRightFootLifted = false;
	int32 PreviousSoundIndex = INDEX_NONE;

#if WITH_DEV_AUTOMATION_TESTS
	friend class FFootstepCadenceTest;
#endif
};
