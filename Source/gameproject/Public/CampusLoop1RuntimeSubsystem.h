#pragma once

#include "CoreMinimal.h"
#include "CampusLoopStateSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "CampusLoop1RuntimeSubsystem.generated.h"

class UCampusLoop1ExamWidget;
class ACampusChaserCharacter;
class ACampusLoop2DoorActor;
class ACampusLoop2KeyPickupActor;
class ACampusLoop2TeacherActor;
class ULightComponent;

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

	bool ShouldRunInWorld(const UWorld& InWorld) const;
	void CachePlayerStartFromWorld();
	void ResetPlayerToLoopStart() const;
	void StopActiveChaser();
	void CacheLightState(ULightComponent* LightComponent);
	void RestoreBaseLighting();
	void ApplyLightingPreset(const FLinearColor& LightColor, float IntensityMultiplier);
	void RestoreGameInput() const;
	void StartHallwayEscape();
	void ApplyCurrentWorldState(ECampusLoopState LoopState);
	void EnsureLoop2Actors();

	UPROPERTY()
	TObjectPtr<UCampusLoop1ExamWidget> ActiveWidget;

	UPROPERTY()
	TObjectPtr<ACampusChaserCharacter> ActiveChaser;

	UPROPERTY()
	TObjectPtr<ACampusLoop2TeacherActor> RuntimeTeacher;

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

	bool bStarted = false;
};
