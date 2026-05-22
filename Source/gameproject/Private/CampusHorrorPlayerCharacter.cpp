#include "CampusHorrorPlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "CampusInventoryComponent.h"
#include "CampusInteractionTraceComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

ACampusHorrorPlayerCharacter::ACampusHorrorPlayerCharacter()
	: WalkSpeed(240.0f)
	, SprintSpeed(520.0f)
	, NormalFOV(90.0f)
	, SprintFOV(96.0f)
	, bIsSprinting(false)
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->SetFieldOfView(NormalFOV);

	InteractionTrace = CreateDefaultSubobject<UCampusInteractionTraceComponent>(TEXT("InteractionTrace"));
	Inventory = CreateDefaultSubobject<UCampusInventoryComponent>(TEXT("Inventory"));

	bUseControllerRotationPitch = true;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
}

void ACampusHorrorPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	FirstPersonCamera->SetFieldOfView(NormalFOV);

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (InputSubsystem && DefaultMappingContext)
	{
		InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
	}
}

void ACampusHorrorPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ACampusHorrorPlayerCharacter::Move);
		}

		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ACampusHorrorPlayerCharacter::Look);
		}

		if (SprintAction)
		{
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &ACampusHorrorPlayerCharacter::StartSprint);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &ACampusHorrorPlayerCharacter::StopSprint);
		}

		if (CrouchAction)
		{
			EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &ACampusHorrorPlayerCharacter::StartCrouch);
			EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Completed, this, &ACampusHorrorPlayerCharacter::StopCrouch);
		}

		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &ACampusHorrorPlayerCharacter::HandleInteractInput);
		}
	}

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ACampusHorrorPlayerCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ACampusHorrorPlayerCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ACampusHorrorPlayerCharacter::Turn);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ACampusHorrorPlayerCharacter::LookUp);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &ACampusHorrorPlayerCharacter::StartSprint);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &ACampusHorrorPlayerCharacter::StopSprint);
	PlayerInputComponent->BindAction(TEXT("Crouch"), IE_Pressed, this, &ACampusHorrorPlayerCharacter::StartCrouch);
	PlayerInputComponent->BindAction(TEXT("Crouch"), IE_Released, this, &ACampusHorrorPlayerCharacter::StopCrouch);
	PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &ACampusHorrorPlayerCharacter::HandleInteractInput);
}

void ACampusHorrorPlayerCharacter::SetSprinting(bool bNewSprinting)
{
	bIsSprinting = bNewSprinting;
	GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
	FirstPersonCamera->SetFieldOfView(bIsSprinting ? SprintFOV : NormalFOV);
}

bool ACampusHorrorPlayerCharacter::TryInteract()
{
	return InteractionTrace && InteractionTrace->TryInteract();
}

void ACampusHorrorPlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();
	MoveForward(MovementVector.Y);
	MoveRight(MovementVector.X);
}

void ACampusHorrorPlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	Turn(LookAxisVector.X);
	LookUp(LookAxisVector.Y);
}

void ACampusHorrorPlayerCharacter::StartSprint()
{
	SetSprinting(true);
}

void ACampusHorrorPlayerCharacter::StopSprint()
{
	SetSprinting(false);
}

void ACampusHorrorPlayerCharacter::StartCrouch()
{
	Crouch();
}

void ACampusHorrorPlayerCharacter::StopCrouch()
{
	UnCrouch();
}

void ACampusHorrorPlayerCharacter::HandleInteractInput()
{
	TryInteract();
}

void ACampusHorrorPlayerCharacter::MoveForward(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		AddMovementInput(GetActorForwardVector(), Value);
	}
}

void ACampusHorrorPlayerCharacter::MoveRight(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		AddMovementInput(GetActorRightVector(), Value);
	}
}

void ACampusHorrorPlayerCharacter::Turn(float Value)
{
	AddControllerYawInput(Value);
}

void ACampusHorrorPlayerCharacter::LookUp(float Value)
{
	AddControllerPitchInput(Value);
}
