// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TraversalComponent.generated.h"

class ACharacter;
class UCharacterMovementComponent;
class UAnimMontage;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class UE5PRACTICE_API UTraversalComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UTraversalComponent();

	// The hero's input calls these.
	void JumpPressed();
	void Dash();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Double jump
	UPROPERTY(EditAnywhere, Category = "Traversal|Jump")
	int32 MaxJumps = 2;

	UPROPERTY(EditAnywhere, Category = "Traversal|Jump")
	TObjectPtr<UAnimMontage> DoubleJumpMontage;

	// Air dash
	UPROPERTY(EditAnywhere, Category = "Traversal|Dash")
	float DashSpeed = 1500.f;

	UPROPERTY(EditAnywhere, Category = "Traversal|Dash")
	float DashTime = 0.25f;

	UPROPERTY(EditAnywhere, Category = "Traversal|Dash")
	TObjectPtr<UAnimMontage> DashMontage;

	// Ledge climb: a ledge this high above the feet can be climbed.
	UPROPERTY(EditAnywhere, Category = "Traversal|Climb")
	float MinLedgeHeight = 60.f;

	UPROPERTY(EditAnywhere, Category = "Traversal|Climb")
	float MaxLedgeHeight = 150.f;

	UPROPERTY(EditAnywhere, Category = "Traversal|Climb")
	float ClimbTime = 0.6f;

	UPROPERTY(EditAnywhere, Category = "Traversal|Climb")
	TObjectPtr<UAnimMontage> ClimbMontage;

	// Wall run
	UPROPERTY(EditAnywhere, Category = "Traversal|Wall Run")
	float WallRunSpeed = 700.f;

	UPROPERTY(EditAnywhere, Category = "Traversal|Wall Run")
	float MaxWallRunTime = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Traversal|Wall Run")
	float WallRunTilt = 20.f;

	UPROPERTY(EditAnywhere, Category = "Traversal|Wall Run")
	bool bShowTraces = true;

private:

	UFUNCTION()
	void OnLanded(const FHitResult& Hit);
	void EndDash();
	bool TryLedgeClimb();

	UFUNCTION()
	void ClimbForward();

	UFUNCTION()
	void FinishClimb();
	bool FindWall(const FVector& Direction, FHitResult& OutHit) const;
	void StartWallRun(const FHitResult& Wall);
	void EndWallRun();
	void JumpOffWall();

	UPROPERTY()
	TObjectPtr<ACharacter> Character;

	UPROPERTY()
	TObjectPtr<UCharacterMovementComponent> Movement;
	float NormalGravity = 1.f;
	bool bDashUsed = false; // one dash per jump

	FTimerHandle DashTimer;
	bool bClimbing = false;

	FVector LedgeTarget; // where the capsule ends up, on top
	bool bWallRunning = false;

	FVector WallNormal; // points out of the wall
	float WallSide = 0.f; // +1: wall on the right, -1: on the left
	float WallRunTimeLeft = 0.f;
	float WallRunCooldown = 0.f; // no new wall run straight after one
	float CurrentTilt = 0.f;

	FRotator MeshBaseRotation;
};
