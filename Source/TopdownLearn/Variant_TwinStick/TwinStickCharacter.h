// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "TwinStickCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
struct FInputActionValue;
class APlayerController;
class UInputAction;
class ATwinStickAoEAttack;
class ATwinStickProjectile;

/**
 *  A player-controlled character for a Twin Stick Shooter game
 *  Automatically rotates to face the aim direction.
 *  Fires projectiles and spawns AoE attacks.
 */
UCLASS(abstract)
class ATwinStickCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom spring arm */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* SpringArm;

	/** Player Camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* Camera;

protected:

	/** Movement input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Gamepad aim input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* StickAimAction;

	/** Mouse aim input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseAimAction;

	/** Dash input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* DashAction;

	/** Shooting input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ShootAction;

	/** AoE attack input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* AoEAction;

	/** Trace channel to use for mouse aim */
	UPROPERTY(EditAnywhere, Category="Input")
	TEnumAsByte<ETraceTypeQuery> MouseAimTraceChannel;

	/** Impulse to apply to the character when dashing */
	UPROPERTY(EditAnywhere, Category="Dash", meta = (ClampMin = 0, ClampMax = 10000, Units = "cm/s"))
	float DashImpulse = 2500.0f;

	/** Type of projectile to spawn when shooting */
	UPROPERTY(EditAnywhere, Category="Projectile")
	TSubclassOf<ATwinStickProjectile> ProjectileClass;

	/** Distance ahead of the character that the projectile will be spawned at */
	UPROPERTY(EditAnywhere, Category="Projectile", meta = (ClampMin = 0, ClampMax = 1000, Units = "cm"))
	float ProjectileOffset = 100.0f;

	/** Type of AoE attack actor to spawn */
	UPROPERTY(EditAnywhere, Category="AoE")
	TSubclassOf<ATwinStickAoEAttack> AoEAttackClass;

	/** Number of starting AoE attack items */
	UPROPERTY(EditAnywhere, Category="AoE")
	int32 Items = 1;

	/** Knockback impulse to apply to the character when they're damaged */
	UPROPERTY(EditAnywhere, Category="Damage", meta = (ClampMin = 0, ClampMax = 1000, Units = "cm"))
	float KnockbackStrength = 2500.0f;

	/** Time to disallow AoE attacks after one is performed */
	UPROPERTY(EditAnywhere, Category="AoE", meta = (ClampMin = 0, ClampMax = 10, Units = "s"))
	float AoECooldownTime = 1.0f;

	/** Speed to blend between our current rotation and the target aim rotation when stick aiming */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 100, Units = "s"))
	float AimRotationInterpSpeed = 10.0f;

	/** Game time of the last AoE attack */
	float LastAoETime = 0.0f;

	/** Aim Yaw Angle in degrees */
	float AimAngle = 0.0f;

	/** Pointer to the player controller assigned to this character */
	TObjectPtr<APlayerController> PlayerController;

	/** If true, the player is using mouse aim */
	bool bUsingMouse = false;

	/** Last held move input */
	FVector2D LastMoveInput;

	/** If true, the player is auto firing while stick aiming */
	bool bAutoFireActive = false;

	/** Time to wait between autofire attempts */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 5, Units = "s"))
	float AutoFireDelay = 0.2f;

	/** Timer to handle stick autofire */
	FTimerHandle AutoFireTimer;

public:
	
	/** Constructor */
	ATwinStickCharacter();

	/** Maximum health */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Health", meta=(ClampMin=1))
	float MaxHealth = 100.0f;

	/** Current health */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Health", meta=(ClampMin=0))
	float Health = 100.0f;

protected:

	/** Gameplay Initialization */
	virtual void BeginPlay() override;

	/** Gameplay cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Possessed by controller initialization */
	virtual void NotifyControllerChanged() override;

public:	
	
	/** Updates the character's rotation to face the aim direction */
	virtual void Tick(float DeltaTime) override;

	/** Adds input bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Handles movement inputs */
	void Move(const FInputActionValue& Value);

	/** Handles joypad aim */
	void StickAim(const FInputActionValue& Value);

	/** Handles mouse aim */
	void MouseAim(const FInputActionValue& Value);

	/** Performs a dash */
	void Dash(const FInputActionValue& Value);

	/** Shoots projectiles */
	void Shoot(const FInputActionValue& Value);

	/** Performs an AoE Attack */
	void AoEAttack(const FInputActionValue& Value);

public:

	/** Handles move inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoMove(float AxisX, float AxisY);

	/** Handles aim inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoAim(float AxisX, float AxisY);

	/** Handles dash inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoDash();

	/** Handles shoot inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoShoot();

	/** Handles aoe attack inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoAoEAttack();

public:

	/** Applies collision impact to the player */
	void HandleDamage(float Damage, const FVector& DamageDirection);

	/** Returns the current health */
	UFUNCTION(BlueprintPure, Category="Health")
	float GetHealth() const { return Health; }

	/** Returns the maximum health */
	UFUNCTION(BlueprintPure, Category="Health")
	float GetMaxHealth() const { return MaxHealth; }

	/** Returns true while this character has health remaining */
	UFUNCTION(BlueprintPure, Category="Health")
	bool IsAlive() const { return Health > 0.0f && !bIsDead; }

	/** Applies damage and returns the damage actually dealt */
	UFUNCTION(BlueprintCallable, Category="Health")
	float ApplyDamage(float DamageAmount);

	/** Restores health up to the maximum */
	UFUNCTION(BlueprintCallable, Category="Health")
	void Heal(float HealAmount);

	/** Handles Unreal damage requests */
	virtual float TakeDamage(float DamageAmount, const struct FDamageEvent& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

protected:

	/** Allows Blueprint code to react to damage */
	UFUNCTION(BlueprintImplementableEvent, Category="Damage", meta = (DisplayName = "Damaged"))
	void BP_Damaged();

	/** Allows Blueprint code to react to health changes */
	UFUNCTION(BlueprintImplementableEvent, Category="Health", meta=(DisplayName="Health Changed"))
	void BP_HealthChanged();

	/** Allows Blueprint code to react to death */
	UFUNCTION(BlueprintImplementableEvent, Category="Health", meta=(DisplayName="Died"))
	void BP_Died();

	bool bIsDead = false;

public:

	/** Gives the player a pickup item */
	void AddPickup();

protected:

	/** Updates the items counter on the Game Mode */
	void UpdateItems();

	/** Updates the health display on the Game Mode */
	void UpdateHealth();

	/** Resets stick the aim autofire flag after the autofire timer has expired */
	void ResetAutoFire();
};
