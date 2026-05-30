#pragma once

#include "CoreMinimal.h"
#include "CampusLoopStateSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "CampusLoop1RuntimeSubsystem.generated.h"

class UCampusLoop1ExamWidget;
class AActor;
class UCampusDoorComponent;
class UCampusInteractableComponent;
class UCampusPickupComponent;
class UCampusVisionDetectorComponent;
class ACampusChaserCharacter;
class ULightComponent;
class UPointLightComponent;
class USkyLightComponent;
class USpotLightComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class GAMEPROJECT_API UCampusLoop1RuntimeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Stealth")
	float GetTeacherSuspicionRatio() const;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Stealth")
	bool ShouldShowTeacherSuspicionUI() const;

private:
	struct FCampusCachedLightState
	{
		FLinearColor LightColor = FLinearColor::White;
		float Intensity = 0.0f;
		EComponentMobility::Type Mobility = EComponentMobility::Static;
	};

	struct FCampusCachedSkyLightState
	{
		FLinearColor LightColor = FLinearColor::White;
		float Intensity = 0.0f;
		EComponentMobility::Type Mobility = EComponentMobility::Static;
	};

	UFUNCTION()
	void StartExam();

	UFUNCTION()
	void HandleExamCompleted();

	UFUNCTION()
	void HandleExamFailed();

	UFUNCTION()
	void HandleLoopStateChanged(ECampusLoopState OldState, ECampusLoopState NewState);

	UFUNCTION()
	void HandleChaserCaught(AActor* CaughtActor);

	UFUNCTION()
	void HandleTeacherTargetSpotted(AActor* TargetActor);

	UFUNCTION()
	void HandleTeacherTargetLost(AActor* TargetActor);

	UFUNCTION()
	void HandleLoop2CabinetOpened(AActor* InteractingActor);

	bool ShouldRunInWorld(const UWorld& InWorld) const;
	void CachePlayerStartFromWorld();
	void ResetPlayerToLoopStart() const;
	void ResetPlayerFromTeacherVision();
	void StopActiveChaser();
	void SetLoop1CameraView() const;
	void RestorePlayerCameraView() const;
	void CacheLightState(ULightComponent* LightComponent);
	void CacheSkyLightState(USkyLightComponent* SkyLightComponent);
	void RestoreBaseLighting();
	void ApplyLightingPreset(const FLinearColor& LightColor, float IntensityMultiplier);
	void ApplyLoop2LightingPreset();
	void ApplyClassroomTraversalCollision() const;
	void RestoreGameInput() const;
	void StartHallwayEscape();
	void ApplyCurrentWorldState(ECampusLoopState LoopState);
	void EnsureLoop2Actors();
	void EnsureLoop2PasswordNoteInteraction();
	void EnsureLoop2CabinetInteraction();
	void EnsureLoop2PlacedKeyInteraction();
	void EnsureLoop2PlacedDoorInteractions();
	void EnsureLoop2TeacherVision();
	void DisableLoop2TeacherVision();
	void UpdateLoop2TeacherSweep();
	void UpdateLoop2TeacherSuspicion(float DeltaTime);
	AActor* EnsureLoop2TeacherActor();
	USceneComponent* EnsureLoop2TeacherVisionPivot();
	void PlaceActorVisualBottomAtFloor(AActor* Actor, const FVector& TargetLocation, const FRotator& TargetRotation, const FVector& TargetScale, float FloorZ) const;
	void RefreshLoop2PlacedKeyAvailability();
	bool PlayerHasLoop2Item(FName ItemId) const;
	AActor* FindLoop2PasswordNoteActor() const;
	AActor* FindLoop2PlacedKeyActor() const;
	AActor* FindLoop2CabinetDoorActor() const;
	void FindLoop2PlacedDoorActors(TArray<AActor*>& OutDoorActors) const;
	AActor* FindLoopTeacherActor() const;

	UPROPERTY()
	TObjectPtr<UCampusLoop1ExamWidget> ActiveWidget;

	UPROPERTY()
	TObjectPtr<ACampusChaserCharacter> ActiveChaser;

	UPROPERTY()
	TObjectPtr<AActor> LoopTeacherActor;

	UPROPERTY()
	TObjectPtr<UCampusVisionDetectorComponent> LoopTeacherVisionDetector;

	UPROPERTY()
	TObjectPtr<USpotLightComponent> LoopTeacherVisionBeam;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> LoopTeacherVisionCone;

	UPROPERTY()
	TObjectPtr<USceneComponent> LoopTeacherVisionPivot;

	UPROPERTY()
	TObjectPtr<AActor> Loop2PlacedKeyActor;

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> Loop2PlacedKeyInteractable;

	UPROPERTY()
	TObjectPtr<UCampusPickupComponent> Loop2PlacedKeyPickup;

	UPROPERTY()
	TObjectPtr<AActor> Loop2PasswordNoteActor;

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> Loop2PasswordNoteInteractable;

	UPROPERTY()
	TObjectPtr<UCampusPickupComponent> Loop2PasswordNotePickup;

	UPROPERTY()
	TObjectPtr<AActor> Loop2CabinetDoorActor;

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> Loop2CabinetDoorInteractable;

	UPROPERTY()
	TObjectPtr<UCampusDoorComponent> Loop2CabinetDoorComponent;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Loop2CabinetHintLight;

	UPROPERTY()
	FVector CachedPlayerStartLocation;

	UPROPERTY()
	FRotator CachedPlayerStartRotation;

	UPROPERTY()
	bool bHasCachedPlayerStart = false;

	TMap<TWeakObjectPtr<ULightComponent>, FCampusCachedLightState> CachedLightStates;
	TMap<TWeakObjectPtr<USkyLightComponent>, FCampusCachedSkyLightState> CachedSkyLightStates;

	FTimerHandle TeacherResetTimerHandle;
	FTimerHandle TeacherSweepTimerHandle;
	FRotator TeacherBaseRotation = FRotator::ZeroRotator;
	float TeacherCurrentSweepYaw = 0.0f;
	float TeacherSweepDirection = 1.0f;
	float TeacherVisionActivatedTime = 0.0f;
	float TeacherSuspicion = 0.0f;
	float TeacherResetQueuedTime = 0.0f;
	bool bTeacherCurrentlySeesPlayer = false;
	bool bTeacherResetQueued = false;

	bool bStarted = false;
};
