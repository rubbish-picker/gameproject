#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "CampusHorrorPlayerCharacter.generated.h"

class UCameraComponent;
class UCampusInteractableComponent;
class UCampusInventoryComponent;
class UCampusInteractionTraceComponent;
class UInputAction;
class UInputMappingContext;

UCLASS()
class GAMEPROJECT_API ACampusHorrorPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ACampusHorrorPlayerCharacter();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Interaction")
	TObjectPtr<UCampusInteractionTraceComponent> InteractionTrace;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Inventory")
	TObjectPtr<UCampusInventoryComponent> Inventory;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Movement")
	float WalkSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Movement")
	float SprintSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Camera")
	float NormalFOV;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Camera")
	float SprintFOV;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Camera")
	float StandingEyeHeight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Camera")
	float CampusCrouchedEyeHeight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Camera")
	float ExamSeatedEyeHeight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Camera")
	float CrouchCameraInterpSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Camera")
	float WalkBobAmplitude;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Camera")
	float WalkBobFrequency;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Camera")
	float SprintBobAmplitude;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Camera")
	float SprintBobFrequency;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campus Horror|Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campus Horror|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campus Horror|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campus Horror|Input")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campus Horror|Input")
	TObjectPtr<UInputAction> InteractAction;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Movement")
	void SetSprinting(bool bNewSprinting);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Interaction")
	bool TryInteract();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Camera")
	void SetExamSeatedCamera(bool bNewExamSeatedCamera);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartSprint();
	void StopSprint();
	void StartCrouch();
	void StopCrouch();
	void HandleInteractInput();
	void HandleInteractReleased();

	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void UpdateCameraMotion(float DeltaTime);
	void UpdateHeldInteract(float DeltaTime);

	bool bIsSprinting;
	bool bExamSeatedCamera;
	bool bInteractHeld = false;
	bool bHoldInteractTriggered = false;
	float CameraBobTime;
	float HeldInteractElapsedSeconds = 0.0f;
	FVector BaseCameraRelativeLocation;

	UPROPERTY(Transient)
	TObjectPtr<UCampusInteractableComponent> HeldInteractable;
};
