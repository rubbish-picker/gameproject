#pragma once

#include "CoreMinimal.h"
#include "CampusLoopStateSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "CampusLoop1RuntimeSubsystem.generated.h"

class UCampusLoop1ExamWidget;
class UCampusVisionDetectorComponent;
class ACampusChaserCharacter;
class ACampusLoop2DoorActor;
class ACampusLoop2KeyPickupActor;
class ULightComponent;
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
	void RestoreBaseLighting();
	void ApplyLightingPreset(const FLinearColor& LightColor, float IntensityMultiplier);
	void RestoreGameInput() const;
	void StartHallwayEscape();
	void ApplyCurrentWorldState(ECampusLoopState LoopState);
	void EnsureLoop2Actors();
	void EnsureLoop2TeacherVision();
	void DisableLoop2TeacherVision();
	void UpdateLoop2TeacherSweep();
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
	TObjectPtr<ACampusLoop2KeyPickupActor> RuntimeKey;

	UPROPERTY()
	TObjectPtr<ACampusLoop2DoorActor> RuntimeDoor;

	UPROPERTY()
	FVector CachedPlayerStartLocation;

	UPROPERTY()
	FRotator CachedPlayerStartRotation;

	UPROPERTY()
	bool bHasCachedPlayerStart = false;

	TMap<TWeakObjectPtr<ULightComponent>, FCampusCachedLightState> CachedLightStates;

	FTimerHandle TeacherResetTimerHandle;
	FTimerHandle TeacherSweepTimerHandle;
	FRotator TeacherBaseRotation = FRotator::ZeroRotator;
	float TeacherCurrentSweepYaw = 0.0f;
	float TeacherSweepDirection = 1.0f;
	float TeacherVisionActivatedTime = 0.0f;
	bool bTeacherResetQueued = false;

	bool bStarted = false;
};
