// Fill out your copyright notice in the Description page of Project Settings.


#include "HeroCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "HeroHUDWidget.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "DrawDebugHelpers.h"
#include "TraversalComponent.h"

// Sets default values
AHeroCharacter::AHeroCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 400.f;
	SpringArm->bUsePawnControlRotation = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	// The hero turns to face where it moves; the mouse turns only the camera.
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);

	// The weapon sits on the hand_r bone, so every animation moves it.
	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(GetMesh(), TEXT("hand_r"));
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Double jump, air dash, ledge climb and wall run.
	Traversal = CreateDefaultSubobject<UTraversalComponent>(TEXT("Traversal"));
}

// Called when the game starts or when spawned
void AHeroCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	Health = MaxHealth; // before the HUD is made, so it shows a full bar

	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		Anim->OnMontageEnded.AddDynamic(this, &AHeroCharacter::HandleMontageEnded);
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(
				PC->GetLocalPlayer()))
		{
			Sub->AddMappingContext(DefaultMappingContext, 0);
		}

		if (HUDClass)
		{
			if (UHeroHUDWidget* HUD = CreateWidget<UHeroHUDWidget>(PC, HUDClass))
			{
				HUD->AddToViewport();
			}
		}
	}
}

// Called every frame
void AHeroCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AHeroCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EIC =
		Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &AHeroCharacter::Move);
		EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AHeroCharacter::Look);
		EIC->BindAction(IA_Jump, ETriggerEvent::Started, this, &ACharacter::Jump);
		EIC->BindAction(IA_Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		EIC->BindAction(IA_Attack, ETriggerEvent::Started, this, &AHeroCharacter::Attack);

		// Jump and Dash go to the Traversal component: it decides what happens.
		EIC->BindAction(IA_Jump, ETriggerEvent::Started, Traversal.Get(), &UTraversalComponent::JumpPressed);
		EIC->BindAction(IA_Dash, ETriggerEvent::Started, Traversal.Get(), &UTraversalComponent::Dash);
	}
}

void AHeroCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();

	if (!Controller) return;

	// Move relative to where the camera looks, ignoring its up/down tilt.
	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(Forward, Input.Y); // W / S
	AddMovementInput(Right, Input.X); // A / D
}

void AHeroCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();

	if (!Controller) return;

	AddControllerYawInput(Input.X);
	AddControllerPitchInput(Input.Y);
}

void AHeroCharacter::AddScore(int32 Amount)
{
	Score += Amount;
	OnScoreChanged.Broadcast(Score);
}

void AHeroCharacter::Heal(float Amount)
{
	Health = FMath::Min(Health + Amount, MaxHealth);
	OnHealthChanged.Broadcast(Health, MaxHealth);
}

float AHeroCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	const float Damage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	Health = FMath::Max(Health - Damage, 0.f);
	OnHealthChanged.Broadcast(Health, MaxHealth);
	return Damage;
}

void AHeroCharacter::Attack()
{
	if (ComboMontages.Num() == 0) return;

	if (!bAttacking) // first click: start the combo
	{
		ComboIndex = 0;
		PlayNextSwing();
	}

	else if (bComboWindowOpen) // clicked inside the window: next swing
	{
		PlayNextSwing();
	}

	else // too early: remember the click
	{
		bAttackQueued = true;
	}
}

void AHeroCharacter::PlayNextSwing()
{
	if (ComboIndex >= ComboMontages.Num()) return; // the last swing has no follow-up

	bAttacking = true;
	bComboWindowOpen = false;
	bAttackQueued = false;

	PlayAnimMontage(ComboMontages[ComboIndex]);

	ComboIndex++;
}

void AHeroCharacter::OpenComboWindow()
{
	bComboWindowOpen = true;

	if (bAttackQueued)
	{
		PlayNextSwing();
	}
}

void AHeroCharacter::CloseComboWindow()
{
	bComboWindowOpen = false;
}

void AHeroCharacter::HandleMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{

	if (!ComboMontages.Contains(Montage)) return; // not one of our swings

	// The next swing cut this one short: the combo goes on.
	if (bInterrupted && ComboMontages.Contains(GetCurrentMontage())) return;

	bAttacking = false;
	bComboWindowOpen = false;
	bAttackQueued = false;

	ComboIndex = 0;
}

void AHeroCharacter::AttackHit()
{
	const FVector Center = GetActorLocation() + GetActorForwardVector() * AttackReach;

	// Find every Pawn inside a sphere in front of the hero.
	TArray<TEnumAsByte<EObjectTypeQuery>> Types;
	Types.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

	TArray<AActor*> Ignore;
	Ignore.Add(this);

	TArray<AActor*> Targets;
	UKismetSystemLibrary::SphereOverlapActors(this, Center, AttackRadius, Types, nullptr, Ignore, Targets);

	for (AActor* Target : Targets)
	{
		UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, nullptr);
	}

	if (bShowAttackDebug) // green: hit something, red: missed
	{
		const FColor Color = Targets.Num() > 0 ? FColor::Green : FColor::Red;
		DrawDebugSphere(GetWorld(), Center, AttackRadius, 12, Color, false, 0.5f);
	}
}