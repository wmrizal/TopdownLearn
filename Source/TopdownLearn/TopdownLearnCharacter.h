// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TopdownLearnCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;

/**
 *  A controllable top-down perspective character
 */
UCLASS(abstract)
class ATopdownLearnCharacter : public ACharacter
{
	GENERATED_BODY()

private:

	/** Top down camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> TopDownCameraComponent;

	/** Camera boom positioning the camera above the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

public:

	/** Constructor */
	ATopdownLearnCharacter();

	/** Maximum health */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Health", meta=(ClampMin=1))
	float MaxHealth = 100.0f;

	/** Current health */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Health", meta=(ClampMin=0))
	float Health = 100.0f;

	/** Initialization */
	virtual void BeginPlay() override;

	/** Update */
	virtual void Tick(float DeltaSeconds) override;

	/** Returns the camera component **/
	UCameraComponent* GetTopDownCameraComponent() const { return TopDownCameraComponent.Get(); }

	/** Returns the Camera Boom component **/
	USpringArmComponent* GetCameraBoom() const { return CameraBoom.Get(); }

	/** Returns the current health */
	UFUNCTION(BlueprintPure, Category="Health")
	float GetHealth() const { return Health; }

	/** Returns the maximum health */
	UFUNCTION(BlueprintPure, Category="Health")
	float GetMaxHealth() const { return MaxHealth; }

	/** Returns true while this character has health remaining */
	UFUNCTION(BlueprintPure, Category="Health")
	bool IsAlive() const { return Health > 0.0f; }

	/** Applies damage and returns the damage actually dealt */
	UFUNCTION(BlueprintCallable, Category="Health")
	float ApplyDamage(float DamageAmount);

	/** Restores health up to the maximum */
	UFUNCTION(BlueprintCallable, Category="Health")
	void Heal(float HealAmount);

	/** Handles Unreal damage requests */
	virtual float TakeDamage(float DamageAmount, const struct FDamageEvent& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

protected:

	/** Allows Blueprint code to react to health changes */
	UFUNCTION(BlueprintImplementableEvent, Category="Health", meta=(DisplayName="Health Changed"))
	void BP_HealthChanged();

	/** Allows Blueprint code to react to death */
	UFUNCTION(BlueprintImplementableEvent, Category="Health", meta=(DisplayName="Died"))
	void BP_Died();

	bool bIsDead = false;
};

