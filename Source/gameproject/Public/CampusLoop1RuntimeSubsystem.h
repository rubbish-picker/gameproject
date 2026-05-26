#pragma once

#include "CoreMinimal.h"
#include "CampusLoopStateSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "CampusLoop1RuntimeSubsystem.generated.h"

class UCampusLoop1ExamWidget;
class UCampusInteractableComponent;
class UCampusPickupComponent;
class UCampusVisionDetectorComponent;
class ACampusChaserCharacter;
class ULightComponent;
class USkyLightComponent;
class USpotLightComponent;

UCLASS()
class GAMEPROJECT_API UCampusLoop1RuntimeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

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

	bool ShouldRunInWorld(const UWorld& InWorld) const;
	void CachePlayerStartFromWorld();
	void ResetPlayerToLoopStart() const;
	void ResetPlayerFromTeacherVision();
	void StopActiveChaser();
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
	void EnsureLoop2PlacedKeyInteraction();
	void EnsureLoop2PlacedDoorInteractions();
	void EnsureLoop2TeacherVision();
	void DisableLoop2TeacherVision();
	void UpdateLoop2TeacherSweep();
	AActor* FindLoop2PlacedKeyActor() const;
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
	TObjectPtr<AActor> Loop2PlacedKeyActor;

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> Loop2PlacedKeyInteractable;

	UPROPERTY()
	TObjectPtr<UCampusPickupComponent> Loop2PlacedKeyPickup;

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
	bool bTeacherResetQueued = false;

	bool bStarted = false;
};
