// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingDummy.generated.h"

class UCapsuleComponent;
class USkeletalMeshComponent;
class UTextRenderComponent;
class USoundBase;

UCLASS()
class UE5PRACTICE_API ATrainingDummy : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ATrainingDummy();

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

protected:
	// Called when the game starts or when spawned
	UPROPERTY(VisibleAnywhere, Category = "Dummy")
	TObjectPtr<UCapsuleComponent> Capsule;

	UPROPERTY(VisibleAnywhere, Category = "Dummy")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Dummy")
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY(EditAnywhere, Category = "Dummy")
	TObjectPtr<USoundBase> HitSound;

	UPROPERTY(VisibleInstanceOnly, Category = "Dummy")
	int32 Hits = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Dummy")
	float TotalDamage = 0.f;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
