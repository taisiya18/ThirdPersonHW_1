#include "MyCharacter.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Perception/AISense_Hearing.h"
#include "UObject/ConstructorHelpers.h"

AMyCharacter::AMyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->bOrientRotationToMovement = true;
		GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	}
	bIsSprinting = false;
	DefaultWalkSpeed = 500.f;
	SprintSpeed = 900.f;
	MaxStamina = 100.f;
	Stamina = MaxStamina;
	StaminaDrainRate = 20.f;
	StaminaRegenRate = 10.f;

	TorchBaseIntensity = 4000.f;
	TorchBaseRadius = 1200.f;

	// Факел, меш крепим к сокету TorchSocket на правой руке
	TorchMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TorchMesh"));
	TorchMesh->SetupAttachment(GetMesh(), TEXT("TorchSocket"));
	TorchMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TorchMesh->SetRelativeScale3D(FVector(0.08f, 0.08f, 0.5f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(TEXT("/Game/LevelPrototyping/Meshes/SM_Cube.SM_Cube"));
	if (CubeMeshObj.Succeeded())
	{
		TorchMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	// Источник света факела, крепим к тому же сокету
	TorchLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TorchLight"));
	TorchLight->SetupAttachment(GetMesh(), TEXT("TorchSocket"));
	TorchLight->SetRelativeLocation(FVector(0.f, 0.f, 30.f));
	TorchLight->Intensity = TorchBaseIntensity;
	TorchLight->AttenuationRadius = TorchBaseRadius;
	TorchLight->bUseTemperature = true;
	TorchLight->Temperature = 2200.f;
	TorchLight->CastShadows = false;
	TorchLight->SetVisibility(false);

	bIsTorchOn = false;

	// Запас горения факела
	MaxTorchFuel = 100.f;
	TorchFuel = MaxTorchFuel;
	TorchFuelDrainRate = 10.f;

	// Действие ввода факела берем из ассета IA_Torch
	static ConstructorHelpers::FObjectFinder<UInputAction> TorchActionObj(TEXT("/Game/Input/Actions/IA_Torch.IA_Torch"));
	if (TorchActionObj.Succeeded())
	{
		TorchAction = TorchActionObj.Object;
	}
}

void AMyCharacter::BeginPlay()
{
	Super::BeginPlay();
	TorchFuel = MaxTorchFuel;
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = DefaultWalkSpeed;
	}
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (UInputMappingContext* IMC = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Default.IMC_Default")))
			{
				Subsystem->AddMappingContext(IMC, 0);
			}
		}
	}
}

void AMyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bIsSprinting)
	{
		UAISense_Hearing::ReportNoiseEvent(GetWorld(), GetActorLocation(), 1.0f, this, 0.f, FName("Sprint"));
		Stamina -= StaminaDrainRate * DeltaTime;
		if (Stamina <= 0.f)
		{
			Stamina = 0.f;
			bIsSprinting = false;
			if (GetCharacterMovement())
				GetCharacterMovement()->MaxWalkSpeed = DefaultWalkSpeed;
		}
	}
	else
	{
		if (Stamina < MaxStamina)
		{
			Stamina += StaminaRegenRate * DeltaTime;
			if (Stamina > MaxStamina)
				Stamina = MaxStamina;
		}
	}

	// Факел горит, тратит запас и по мере расхода слабеет
	if (bIsTorchOn)
	{
		TorchFuel -= TorchFuelDrainRate * DeltaTime;
		if (TorchFuel <= 0.f)
		{
			TorchFuel = 0.f;
			bIsTorchOn = false;
			if (TorchLight)
				TorchLight->SetVisibility(false);
		}
		else if (TorchLight)
		{
			const float FuelRatio = TorchFuel / MaxTorchFuel;
			TorchLight->SetIntensity(TorchBaseIntensity * FuelRatio);
			TorchLight->SetAttenuationRadius(TorchBaseRadius * (0.4f + 0.6f * FuelRatio));
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Green,
			FString::Printf(TEXT("Stamina: %.0f / %.0f"), Stamina, MaxStamina));
		GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Orange,
			FString::Printf(TEXT("Torch Fuel: %.0f / %.0f"), TorchFuel, MaxTorchFuel));
	}
}

void AMyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyCharacter::Move);
		if (LookAction)
			EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyCharacter::Look);
		if (SprintAction)
		{
			EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &AMyCharacter::StartSprint);
			EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &AMyCharacter::StopSprint);
		}
		if (InteractAction)
			EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &AMyCharacter::Interact);
		if (TorchAction)
			EnhancedInput->BindAction(TorchAction, ETriggerEvent::Started, this, &AMyCharacter::ToggleTorch);
		if (JumpAction)
		{
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		}
	}
}

void AMyCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();
	if (Controller)
	{
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AMyCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	if (Controller)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AMyCharacter::StartSprint(const FInputActionValue& Value)
{
	if (Stamina > 0.f)
	{
		bIsSprinting = true;
		if (GetCharacterMovement())
			GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
	}
}

void AMyCharacter::StopSprint(const FInputActionValue& Value)
{
	bIsSprinting = false;
	if (GetCharacterMovement())
		GetCharacterMovement()->MaxWalkSpeed = DefaultWalkSpeed;
}

void AMyCharacter::Interact(const FInputActionValue& Value)
{
	OnInteract.Broadcast();
}

void AMyCharacter::ToggleTorch()
{
	// Без запаса факел не зажечь
	if (!bIsTorchOn && TorchFuel <= 0.f)
	{
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Red, TEXT("Torch is out of fuel"));
		return;
	}

	bIsTorchOn = !bIsTorchOn;
	if (TorchLight)
	{
		if (bIsTorchOn)
		{
			const float FuelRatio = TorchFuel / MaxTorchFuel;
			TorchLight->SetIntensity(TorchBaseIntensity * FuelRatio);
			TorchLight->SetAttenuationRadius(TorchBaseRadius * (0.4f + 0.6f * FuelRatio));
		}
		TorchLight->SetVisibility(bIsTorchOn);
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Yellow,
			bIsTorchOn ? TEXT("Torch: ON") : TEXT("Torch: OFF"));
	}
}

void AMyCharacter::RefillTorch(float Amount)
{
	TorchFuel += Amount;
	if (TorchFuel > MaxTorchFuel)
	{
		TorchFuel = MaxTorchFuel;
	}
}
