// Fill out your copyright notice in the Description page of Project Settings.


#include "TraversalComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"

// Sets default values for this component's properties
UTraversalComponent::UTraversalComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UTraversalComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	Character = Cast<ACharacter>(GetOwner());
	if (!Character) return;
	Movement = Character->GetCharacterMovement();

	Character->JumpMaxCount = MaxJumps; // 2: one more jump in the air

	Character->LandedDelegate.AddDynamic(this, &UTraversalComponent::OnLanded);

	NormalGravity = Movement->GravityScale;

	MeshBaseRotation = Character->GetMesh()->GetRelativeRotation();
}

void UTraversalComponent::OnLanded(const FHitResult& Hit)
{
	bDashUsed = false; // the dash is ready again
}

void UTraversalComponent::JumpPressed()
{
	if (!Character || bClimbing) return;

	if (bWallRunning) // on a wall: jump away from it
	{
		JumpOffWall();
		return;
	}

	if (TryLedgeClimb()) return; // a ledge in front: climb it

	// In the air with a jump left: this one is the double jump.
	if (Movement->IsFalling() && DoubleJumpMontage && Character->JumpCurrentCount < Character->JumpMaxCount)
	{
		Character->PlayAnimMontage(DoubleJumpMontage);
	}

	Character->Jump();
}

void UTraversalComponent::Dash()
{
	// In the air only, once per jump, not while on a wall.
	if (!Character || !Movement->IsFalling()) return;
	if (bDashUsed || bWallRunning) return;

	bDashUsed = true;

	const FVector Forward = Character->GetActorForwardVector();

	// Replace the velocity. Its Z is 0, so the dash is flat.
	Character->LaunchCharacter(Forward * DashSpeed, true, true);

	Movement->GravityScale = 0.f; // no drop while dashing
	if (DashMontage)
	{
		// Double speed: the clip then fits the short dash.
		Character->PlayAnimMontage(DashMontage, 2.f);
	}

	GetWorld()->GetTimerManager().SetTimer(DashTimer, this, &UTraversalComponent::EndDash, DashTime);
}

void UTraversalComponent::EndDash()
{
	Movement->GravityScale = NormalGravity;

	// Back to running speed, so the dash does not go on and on.
	const float Run = Movement->MaxWalkSpeed;

	Movement->Velocity = Movement->Velocity.GetClampedToMaxSize(Run);

	if (DashMontage)
	{
		Character->StopAnimMontage(DashMontage);
	}
}

bool UTraversalComponent::TryLedgeClimb()
{

	UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const FVector Forward = Character->GetActorForwardVector();
	const FVector Feet = Character->GetActorLocation() - FVector(0.f, 0.f, HalfHeight);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Character);

	// 1. Something in front of the hero, at knee height?
	FHitResult Front;
	const FVector Knee = Feet + FVector(0.f, 0.f, 50.f);
	const FVector Ahead = Knee + Forward * (Radius + 50.f);

	if (!GetWorld()->LineTraceSingleByChannel(Front, Knee, Ahead, ECC_Visibility, Params))
	{
		return false;
	}

	// 2. Look down onto it, just past its edge: in reach, and flat?
	const FVector Edge = Front.ImpactPoint + Forward * 30.f;
	const FVector Above(Edge.X, Edge.Y, Feet.Z + MaxLedgeHeight + 10.f);
	const FVector Below(Edge.X, Edge.Y, Feet.Z + MinLedgeHeight);

	FHitResult Top;

	const bool bTop = GetWorld()->LineTraceSingleByChannel(Top, Above, Below, ECC_Visibility, Params);

	if (!bTop || Top.ImpactNormal.Z < 0.7f) // no top, or not flat
	{
		return false;
	}

	if (bShowTraces)
	{
		const FVector Hit = Top.ImpactPoint;
		DrawDebugLine(GetWorld(), Knee, Ahead, FColor::Green, false, 2.f);
		DrawDebugLine(GetWorld(), Above, Hit, FColor::Green, false, 2.f);
	}

	// 3. Is there room to stand up there?
	LedgeTarget = Top.ImpactPoint + FVector(0.f, 0.f, HalfHeight + 2.f);

	const FCollisionShape Body = FCollisionShape::MakeCapsule(Radius, HalfHeight);

	if (GetWorld()->OverlapBlockingTestByChannel(LedgeTarget, FQuat::Identity, ECC_Pawn, Body, Params))
	{
		return false;
	}

	// Climb: stop normal movement, play the climb, lift the capsule.
	bClimbing = true;

	Movement->StopMovementImmediately();
	Movement->SetMovementMode(MOVE_Flying); // no gravity while we lift

		if (ClimbMontage)
		{
			Character->PlayAnimMontage(ClimbMontage);
		}

	// First up, against the ledge's face, to the final height.
	FVector Up = Front.ImpactPoint - Forward * (Radius + 5.f);
	Up.Z = LedgeTarget.Z;

	FLatentActionInfo Then(0, 1, TEXT("ClimbForward"), this);
	UKismetSystemLibrary::MoveComponentTo(Capsule, Up, Character->GetActorRotation(), false, false, ClimbTime * 0.6f,
		false, EMoveComponentAction::Move, Then);

	return true;
}

void UTraversalComponent::ClimbForward()
{
	// Up is done: now forward, onto the top.
	UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	FLatentActionInfo Then(0, 2, TEXT("FinishClimb"), this);
	UKismetSystemLibrary::MoveComponentTo(Capsule, LedgeTarget, Character->GetActorRotation(), false, true, ClimbTime * 0.4f,
		false, EMoveComponentAction::Move, Then);
}

void UTraversalComponent::FinishClimb()
{
	bClimbing = false;
	Movement->SetMovementMode(MOVE_Walking);
}

bool UTraversalComponent::FindWall(const FVector& Direction, FHitResult& OutHit) const
{
	const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	const float Reach = Capsule->GetScaledCapsuleRadius() + 50.f;
	const FVector Start = Character->GetActorLocation();
	const FVector End = Start + Direction * Reach;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Character);

	const bool bHit = GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, ECC_Visibility, Params);

	// A wall is close to upright: not a floor, not a roof.
	const bool bWall = bHit && FMath::Abs(OutHit.ImpactNormal.Z) < 0.3f;

	if (bShowTraces)
	{
		DrawDebugLine(GetWorld(), Start, End, bWall ? FColor::Green : FColor::Red);
	}

	return bWall;
}

// Called every frame
void UTraversalComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Character || bClimbing) return;

	WallRunCooldown -= DeltaTime;

	if (bWallRunning)
	{
		FHitResult Wall;

		WallRunTimeLeft -= DeltaTime;

		if (WallRunTimeLeft <= 0.f || !FindWall(-WallNormal, Wall))
		{
			EndWallRun(); // out of time, or the wall ended
		}
		else
		{
			// Run along the wall, the way we were already going.
			WallNormal = Wall.ImpactNormal;

			FVector Along = FVector::CrossProduct(WallNormal, FVector::UpVector);

			if (FVector::DotProduct(Along, Movement->Velocity) < 0.f)
			{
				Along = -Along;
			}
			Movement->Velocity = Along * WallRunSpeed;
		}
	}
	else if (Movement->IsFalling() && WallRunCooldown <= 0.f
		&& Movement->Velocity.Z <= 0.f
		&& Movement->Velocity.Size2D() > 300.f)
	{
		// Past the top of a jump and moving: a wall on either side?
		FHitResult Wall;

		const FVector Right = Character->GetActorRightVector();

		if (FindWall(Right, Wall) || FindWall(-Right, Wall))
		{
			StartWallRun(Wall);
		}

	}

	// Lean the mesh away from the wall, a little more each frame.
	const float Target = bWallRunning ? WallSide * WallRunTilt : 0.f;
	CurrentTilt = FMath::FInterpTo(CurrentTilt, Target, DeltaTime, 10.f);

	const float Roll = FMath::DegreesToRadians(CurrentTilt);
	const FQuat Lean(FVector::ForwardVector, Roll);
	const FQuat Base = MeshBaseRotation.Quaternion();

	Character->GetMesh()->SetRelativeRotation(Lean * Base);
}

void UTraversalComponent::StartWallRun(const FHitResult& Wall)
{
	bWallRunning = true;
	WallNormal = Wall.ImpactNormal;
	WallRunTimeLeft = MaxWallRunTime;

	// +1 when the wall is on the hero's right, -1 when it is on the left.
	const FVector Right = Character->GetActorRightVector();

	WallSide = FVector::DotProduct(-WallNormal, Right) > 0.f ? 1.f : -1.f;

	// Flying has no gravity, and the Anim BP plays the run cycle
	// instead of a fall.

	Movement->SetMovementMode(MOVE_Flying);
	Movement->MaxFlySpeed = WallRunSpeed;
}

void UTraversalComponent::EndWallRun()
{
	bWallRunning = false;
	WallRunCooldown = 0.5f;
	Movement->SetMovementMode(MOVE_Falling);
}

void UTraversalComponent::JumpOffWall()
{
	// Push out from the wall and up; keep the speed along the wall.
	const FVector Push = WallNormal * 600.f + FVector(0.f, 0.f, 700.f);
	EndWallRun();
	Character->LaunchCharacter(Push, false, true);
}