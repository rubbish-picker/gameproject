#include "CampusHorrorPlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "CampusInteractableComponent.h"
#include "CampusInventoryComponent.h"
#include "CampusInteractionTraceComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

ACampusHorrorPlayerCharacter::ACampusHorrorPlayerCharacter()
	: WalkSpeed(240.0f)
	, SprintSpeed(520.0f)
	, NormalFOV(88.0f)
	, SprintFOV(96.0f)
	, StandingEyeHeight(58.0f)
	, CampusCrouchedEyeHeight(42.0f)
	, ExamSeatedEyeHeight(50.0f)
	, CrouchCameraInterpSpeed(5.5f)
	, WalkBobAmplitude(0.0f)
	, WalkBobFrequency(0.0f)
	, SprintBobAmplitude(0.0f)
	, SprintBobFrequency(0.0f)
	, bIsSprinting(false)
	, bExamSeatedCamera(false)
	, CameraBobTime(0.0f)
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(30.0f, 96.0f);

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, StandingEyeHeight));
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->SetFieldOfView(NormalFOV);

	InteractionTrace = CreateDefaultSubobject<UCampusInteractionTraceComponent>(TEXT("InteractionTrace"));
	Inventory = CreateDefaultSubobject<UCampusInventoryComponent>(TEXT("Inventory"));

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MaxAcceleration = 1450.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1700.0f;
	GetCharacterMovement()->GroundFriction = 7.5f;
	GetCharacterMovement()->DefaultLandMovementMode = MOVE_Walking;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	GetCharacterMovement()->GravityScale = 1.0f;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->MaxWalkSpeedCrouched = 120.0f;
	GetCharacterMovement()->SetCrouchedHalfHeight(72.0f);
}

void ACampusHorrorPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	StandingEyeHeight = 58.0f;
	CampusCrouchedEyeHeight = 42.0f;
	ExamSeatedEyeHeight = 50.0f;
	CrouchCameraInterpSpeed = 5.5f;
	WalkBobAmplitude = 0.0f;
	WalkBobFrequency = 0.0f;
	SprintBobAmplitude = 0.0f;
	SprintBobFrequency = 0.0f;
	NormalFOV = 88.0f;
	SprintFOV = 96.0f;

	GetCapsuleComponent()->SetCapsuleSize(30.0f, 96.0f);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MaxAcceleration = 1450.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1700.0f;
	GetCharacterMovement()->GroundFriction = 7.5f;
	GetCharacterMovement()->MaxWalkSpeedCrouched = 120.0f;
	GetCharacterMovement()->SetCrouchedHalfHeight(72.0f);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	FirstPersonCamera->SetFieldOfView(NormalFOV);
	BaseCameraRelativeLocation = FVector(0.0f, 0.0f, StandingEyeHeight);
	FirstPersonCamera->SetRelativeLocation(BaseCameraRelativeLocation);

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (InputSubsystem && DefaultMappingContext)
	{
		InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
	}
}

void ACampusHorrorPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateHeldInteract(DeltaTime);
	UpdateCameraMotion(DeltaTime);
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

		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &ACampusHorrorPlayerCharacter::HandleInteractInput);
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Completed, this, &ACampusHorrorPlayerCharacter::HandleInteractReleased);
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Canceled, this, &ACampusHorrorPlayerCharacter::HandleInteractReleased);
		}
	}

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ACampusHorrorPlayerCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ACampusHorrorPlayerCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ACampusHorrorPlayerCharacter::Turn);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ACampusHorrorPlayerCharacter::LookUp);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &ACampusHorrorPlayerCharacter::StartSprint);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &ACampusHorrorPlayerCharacter::StopSprint);
	PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &ACampusHorrorPlayerCharacter::StartCrouch);
	PlayerInputComponent->BindKey(EKeys::C, IE_Released, this, &ACampusHorrorPlayerCharacter::StopCrouch);
	PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &ACampusHorrorPlayerCharacter::HandleInteractInput);
	PlayerInputComponent->BindAction(TEXT("Interact"), IE_Released, this, &ACampusHorrorPlayerCharacter::HandleInteractReleased);
}

void ACampusHorrorPlayerCharacter::SetSprinting(bool bNewSprinting)
{
	bIsSprinting = bNewSprinting;
	GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
}

bool ACampusHorrorPlayerCharacter::TryInteract()
{
	return InteractionTrace && InteractionTrace->TryInteract();
}

void ACampusHorrorPlayerCharacter::SetExamSeatedCamera(bool bNewExamSeatedCamera)
{
	bExamSeatedCamera = bNewExamSeatedCamera;
	if (bExamSeatedCamera)
	{
		BaseCameraRelativeLocation.Z = ExamSeatedEyeHeight;
	}
	else if (!bIsCrouched)
	{
		BaseCameraRelativeLocation.Z = StandingEyeHeight;
	}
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

void ACampusHorrorPlayerCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	if (!FirstPersonCamera)
	{
		return;
	}

	BaseCameraRelativeLocation.Z += ScaledHalfHeightAdjust;
	FVector CameraLocation = FirstPersonCamera->GetRelativeLocation();
	CameraLocation.Z += ScaledHalfHeightAdjust;
	FirstPersonCamera->SetRelativeLocation(CameraLocation);
}

void ACampusHorrorPlayerCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	if (!FirstPersonCamera)
	{
		return;
	}

	BaseCameraRelativeLocation.Z -= ScaledHalfHeightAdjust;
	FVector CameraLocation = FirstPersonCamera->GetRelativeLocation();
	CameraLocation.Z -= ScaledHalfHeightAdjust;
	FirstPersonCamera->SetRelativeLocation(CameraLocation);
}

void ACampusHorrorPlayerCharacter::HandleInteractInput()
{
	if (!InteractionTrace)
	{
		return;
	}

	UCampusInteractableComponent* FocusedInteractable = InteractionTrace->GetFocusedInteractable();
	if (!FocusedInteractable || !FocusedInteractable->CanInteract(this))
	{
		HeldInteractable = nullptr;
		bInteractHeld = false;
		bHoldInteractTriggered = false;
		HeldInteractElapsedSeconds = 0.0f;
		return;
	}

	if (!FocusedInteractable->bRequiresHold)
	{
		TryInteract();
		return;
	}

	HeldInteractable = FocusedInteractable;
	HeldInteractElapsedSeconds = 0.0f;
	bHoldInteractTriggered = false;
	bInteractHeld = true;
}

void ACampusHorrorPlayerCharacter::HandleInteractReleased()
{
	bInteractHeld = false;
	bHoldInteractTriggered = false;
	HeldInteractElapsedSeconds = 0.0f;
	HeldInteractable = nullptr;
}

void ACampusHorrorPlayerCharacter::MoveForward(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		const FRotator YawRotation(0.0f, GetControlRotation().Yaw, 0.0f);
		AddMovementInput(YawRotation.Vector(), Value);
	}
}

void ACampusHorrorPlayerCharacter::MoveRight(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		const FRotator YawRotation(0.0f, GetControlRotation().Yaw, 0.0f);
		AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Value);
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

void ACampusHorrorPlayerCharacter::UpdateCameraMotion(float DeltaTime)
{
	if (!FirstPersonCamera)
	{
		return;
	}

	const FVector HorizontalVelocity(GetVelocity().X, GetVelocity().Y, 0.0f);
	const float HorizontalSpeed = HorizontalVelocity.Size();
	const bool bGroundedMovement = HorizontalSpeed > 8.0f && GetCharacterMovement()->IsMovingOnGround();
	const float SpeedAlpha = FMath::Clamp(HorizontalSpeed / FMath::Max(SprintSpeed, 1.0f), 0.0f, 1.0f);
	const float TargetEyeHeight = bExamSeatedCamera ? ExamSeatedEyeHeight : (bIsCrouched ? CampusCrouchedEyeHeight : StandingEyeHeight);
	const float CameraHeightInterpSpeed = bExamSeatedCamera ? 12.0f : CrouchCameraInterpSpeed;
	BaseCameraRelativeLocation.Z = FMath::FInterpTo(BaseCameraRelativeLocation.Z, TargetEyeHeight, DeltaTime, CameraHeightInterpSpeed);

	const FVector LocalVelocity = GetActorTransform().InverseTransformVectorNoScale(HorizontalVelocity);
	const float ForwardAlpha = FMath::Clamp(LocalVelocity.X / FMath::Max(SprintSpeed, 1.0f), -1.0f, 1.0f);
	const float RightAlpha = FMath::Clamp(LocalVelocity.Y / FMath::Max(WalkSpeed, 1.0f), -1.0f, 1.0f);

	FVector TargetCameraOffset = FVector::ZeroVector;
	if (bGroundedMovement)
	{
		TargetCameraOffset.X = -ForwardAlpha * (bIsSprinting ? 4.2f : 1.8f);
		TargetCameraOffset.Y = -RightAlpha * 1.6f;
		TargetCameraOffset.Z = -SpeedAlpha * (bIsSprinting ? 1.6f : 0.6f);
	}

	const FVector CurrentCameraOffset = FirstPersonCamera->GetRelativeLocation() - BaseCameraRelativeLocation;
	const float OffsetInterpSpeed = bGroundedMovement ? 10.0f : 14.0f;
	const FVector CameraOffset = FMath::VInterpTo(CurrentCameraOffset, TargetCameraOffset, DeltaTime, OffsetInterpSpeed);

	const float TargetFOV = NormalFOV + (bGroundedMovement ? SpeedAlpha * 1.0f : 0.0f) + (bIsSprinting && bGroundedMovement ? SprintFOV - NormalFOV : 0.0f);
	const float CurrentFOV = FMath::FInterpTo(FirstPersonCamera->FieldOfView, TargetFOV, DeltaTime, 7.0f);
	FirstPersonCamera->SetFieldOfView(CurrentFOV);
	FirstPersonCamera->SetRelativeLocation(BaseCameraRelativeLocation + CameraOffset);
}

void ACampusHorrorPlayerCharacter::UpdateHeldInteract(float DeltaTime)
{
	if (!bInteractHeld || bHoldInteractTriggered || !InteractionTrace || !HeldInteractable)
	{
		return;
	}

	if (InteractionTrace->GetFocusedInteractable() != HeldInteractable
		|| !HeldInteractable->CanInteract(this)
		|| (HeldInteractable->bRequireDirectTrace && !InteractionTrace->IsDirectlyTracingFocusedInteractable()))
	{
		bInteractHeld = false;
		bHoldInteractTriggered = false;
		HeldInteractElapsedSeconds = 0.0f;
		HeldInteractable = nullptr;
		return;
	}

	HeldInteractElapsedSeconds += FMath::Max(0.0f, DeltaTime);
	if (HeldInteractElapsedSeconds >= FMath::Max(0.1f, HeldInteractable->HoldDurationSeconds))
	{
		bHoldInteractTriggered = true;
		InteractionTrace->TryInteract();
		bInteractHeld = false;
		HeldInteractElapsedSeconds = 0.0f;
		HeldInteractable = nullptr;
	}
}
