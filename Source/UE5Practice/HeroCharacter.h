// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HeroCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class UHeroHUDWidget;
struct FInputActionValue;

class UAnimMontage;
class UStaticMeshComponent;
class UTraversalComponent;

// Delegates: "something changed" messages that other objects can listen to.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnScoreChanged, int32, NewScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChanged, float, NewHealth, float, NewMaxHealth);

UCLASS()
class UE5PRACTICE_API AHeroCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AHeroCharacter();

	// Stats: pickups and damage change them only through these functions.
	UFUNCTION(BlueprintCallable, Category = "Stats")
	void AddScore(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Stats")
	void Heal(float Amount);
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Stats")
	int32 GetScore() const { return Score; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetMaxHealth() const { return MaxHealth; }

	// Anyone can listen. The HUD does, so it only updates when a value changes.
	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnScoreChanged OnScoreChanged;

	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnHealthChanged OnHealthChanged;

	// Combat: the notifies on the swing montages call these.
	void OpenComboWindow();
	void CloseComboWindow();
	void AttackHit();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// Camera: a spring arm holds the camera behind the hero.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	// Input: empty slots here, filled in BP_Hero's Details panel.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Move;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Look;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Jump;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Attack;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Dash;

	// Advanced moves live in their own component.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Traversal")
	TObjectPtr<UTraversalComponent> Traversal;

	// Stats. Score and Health can be watched in Play, but only C++ changes them.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MaxHealth = 100.f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stats")
	float Health = 0.f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stats")
	int32 Score = 0;

	// HUD: the widget class is picked in BP_Hero (WBP_HUD).
	UPROPERTY(EditAnywhere, Category = "HUD")
	TSubclassOf<UHeroHUDWidget> HUDClass;

	// Combat: the weapon follows the right hand; the swings are picked in BP_Hero.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	UPROPERTY(EditAnywhere, Category = "Combat")
	TArray<TObjectPtr<UAnimMontage>> ComboMontages;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float AttackDamage = 20.f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float AttackReach = 100.f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float AttackRadius = 60.f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	bool bShowAttackDebug = true;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	void Attack();
	void PlayNextSwing();

	UFUNCTION()

	void HandleMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	int32 ComboIndex = 0; // which swing plays next

	bool bAttacking = false;
	bool bComboWindowOpen = false;
	bool bAttackQueued = false; // clicked too early: swing when the window opens
};
