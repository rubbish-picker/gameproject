#pragma once

#include "CoreMinimal.h"
#include "CampusLoopStateSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "CampusLoop1RuntimeSubsystem.generated.h"

class UCampusLoop1ExamWidget;
class UCampusEndingPopupWidget;
class UCampusStartMenuWidget;
class AActor;
class UCampusDoorComponent;
class UCampusInteractableComponent;
class UCampusPickupComponent;
class UCampusVisionDetectorComponent;
class ACampusChaserCharacter;
class UAudioComponent;
class UBoxComponent;
class ULightComponent;
class UPointLightComponent;
class UPrimitiveComponent;
class USoundBase;
class USkyLightComponent;
class USpotLightComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class AExponentialHeightFog;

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

	struct FCampusLoop2LampLight
	{
		TWeakObjectPtr<AActor> LampActor;
		TWeakObjectPtr<UStaticMeshComponent> LampMeshComponent;
		TWeakObjectPtr<UStaticMesh> OriginalMesh;
		TWeakObjectPtr<USpotLightComponent> LightComponent;
		EComponentMobility::Type OriginalMeshMobility = EComponentMobility::Static;
		FVector OriginalMeshRelativeLocation = FVector::ZeroVector;
		FRotator OriginalMeshRelativeRotation = FRotator::ZeroRotator;
		FVector OriginalMeshRelativeScale = FVector::OneVector;
		FVector OriginalMeshBoundsOrigin = FVector::ZeroVector;
		float BaseIntensity = 0.0f;
		float Frequency = 1.0f;
		float Phase = 0.0f;
		float LastFlashSoundTime = -1000.0f;
		bool bDangerRed = false;
		bool bUsingOffMesh = false;
	};

	UFUNCTION()
	void StartExam();

	UFUNCTION()
	void HandleExamCompleted();

	UFUNCTION()
	void CompleteLoop1ExamTransition();

	UFUNCTION()
	void HandleExamFailed();

	UFUNCTION()
	void HandleStartMenuStartGame();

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

	UFUNCTION()
	void HandleLoop2PasswordNotePickedUp(AActor* Picker, FName ItemId);

	UFUNCTION()
	void HandleLoop1ExamEntryInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable);

	UFUNCTION()
	void HandleHallwayExitInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable);

	bool ShouldRunInWorld(const UWorld& InWorld) const;
	bool IsHallwayTeacherThreatContext() const;
	bool IsHallwayTeacherSeeingPlayer() const;
	void CachePlayerStartFromWorld();
	void ResetPlayerToLoopStart() const;
	void ResetPlayerFromTeacherVision();
	void RestartHallwayStealthChase();
	void ResetLoop2StealthPickupState();
	void StopActiveChaser();
	void SetLoop1CameraView() const;
	void RestorePlayerCameraView() const;
	void CacheLightState(ULightComponent* LightComponent);
	void CacheSkyLightState(USkyLightComponent* SkyLightComponent);
	void RestoreBaseLighting();
	void ApplyLightingPreset(const FLinearColor& LightColor, float IntensityMultiplier);
	void ApplyLoop2LightingPreset();
	void EnsureLoop2LampLights();
	bool ShouldKeepLoop2Light(const ULightComponent* LightComponent) const;
	void SuppressLoop2BackgroundLighting();
	void UpdateLoop2LampFlicker();
	void StopLoop2LampFlicker();
	void PlayLoop2BreakSound();
	USoundBase* LoadExamBellSound(TObjectPtr<USoundBase>& CachedSound, const TCHAR* SoundPath, const TCHAR* LogName);
	void UpdateLoop2EarringSound();
	void StopLoop2EarringSound();
	void FadeOutLoop2EarringSound(float FadeOutDuration);
	void StartLoop2Bgm(bool bStartLayer1 = true);
	void StartLoop2HallwayBgm();
	void StopLoop2Bgm();
	void UpdateLoop2Bgm();
	void RestartLoop2BgmLoop();
	float GetLoop2BgmPlaybackOffset() const;
	void UpdateLoop2BgmLayer1();
	void UpdateLoop2BgmLayer2();
	void UpdateLoop2BgmLayer3();
	bool TryShowStartMenu(UCampusLoopStateSubsystem* LoopSubsystem);
	void HideStartMenuAndEnterGame();
	void EnsureLoop2VisionFog();
	void ApplyClassroomTraversalCollision() const;
	void RestoreGameInput() const;
	void StartHallwayEscape();
	void CompleteHallwayEscape();
	void ShowHallwayEndingPopup();
	void ClearHallwayEndingPopup();
	void ApplyCurrentWorldState(ECampusLoopState LoopState);
	void EnsureLoop1ExamEntryInteraction();
	void DisableLoop1ExamEntryInteraction();
	void EnsureLoop1TeacherIdle();
	void EnsureLoop2Actors();
	void EnsureLoop2PasswordNoteInteraction();
	void EnsureLoop2CabinetInteraction();
	void EnsureLoop2PlacedKeyInteraction();
	void EnsureLoop2PlacedDoorInteractions();
	void EnsureLoop2TeacherVision();
	void EnsureHallwayPreviewTeacher();
	void EnsureHallwayExitZone();
	UCampusDoorComponent* EnsureHallwayTeacherTrapDoor();
	void DisableLoop2TeacherVision();
	void CleanupHallwayLoop2TeacherActor();
	void ResetTeacherSuspicionState();
	void UpdateLoop2TeacherSweep();
	void UpdateHallwayTeacherTrapVision();
	void UpdateLoop2TeacherSuspicion(float DeltaTime);
	void UpdateLoop2TeacherPatrol(float DeltaTime);
	void UpdateLoop2TeacherVisionPivotTransform(const TCHAR* Context);
	void PrepareLoop2TeacherDebugSideScreenshot();
	void RestoreLoop2TeacherDebugSideScreenshotCamera();
	void LogLoop2TeacherState(const TCHAR* Context, AActor* TargetActor = nullptr) const;
	void LogLoop2TeacherConeDiagnostics(const TCHAR* Context, AActor* TargetActor = nullptr);
	void LogLoop2TeacherSelfTest(const TCHAR* Context);
	void DrawLoop2TeacherDebugAxes() const;
	void ResetLoop2TeacherTransformDiagnostics();
	AActor* EnsureLoop2TeacherActor();
	USceneComponent* EnsureLoop2TeacherVisionPivot();
	void PlaceActorVisualBottomAtFloor(AActor* Actor, const FVector& TargetLocation, const FRotator& TargetRotation, const FVector& TargetScale, float FloorZ) const;
	void RefreshLoop2PlacedKeyAvailability();
	bool PlayerHasLoop2Item(FName ItemId) const;
	AActor* FindLoop2PasswordNoteActor() const;
	AActor* FindLoop2PlacedKeyActor() const;
	AActor* FindHallwayExitMarkerActor() const;
	AActor* SpawnLoop2PlacedKeyActor(UStaticMesh* KeyMesh) const;
	AActor* FindLoop2CabinetDoorActor() const;
	void FindLoop2PlacedDoorActors(TArray<AActor*>& OutDoorActors) const;
	AActor* FindLoopTeacherActor() const;

	UPROPERTY()
	TObjectPtr<UCampusLoop1ExamWidget> ActiveWidget;

	UPROPERTY()
	TObjectPtr<UCampusEndingPopupWidget> EndingPopupWidget;

	UPROPERTY()
	TObjectPtr<UCampusStartMenuWidget> StartMenuWidget;

	bool bLoop1ExamRetryPending = false;

	UPROPERTY()
	TObjectPtr<AActor> Loop1ExamEntryActor;

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> Loop1ExamEntryInteractable;

	UPROPERTY()
	TObjectPtr<ACampusChaserCharacter> ActiveChaser;

	UPROPERTY()
	TObjectPtr<AActor> LoopTeacherActor;

	UPROPERTY()
	TObjectPtr<UCampusVisionDetectorComponent> LoopTeacherVisionDetector;

	UPROPERTY()
	TObjectPtr<USpotLightComponent> LoopTeacherVisionBeam;

	UPROPERTY()
	TObjectPtr<USceneComponent> LoopTeacherVisionPivot;

	UPROPERTY()
	TObjectPtr<AExponentialHeightFog> Loop2VisionFog;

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
	TObjectPtr<UPointLightComponent> Loop2PasswordNoteHintLight;

	UPROPERTY()
	TObjectPtr<AActor> Loop2CabinetDoorActor;

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> Loop2CabinetDoorInteractable;

	UPROPERTY()
	TObjectPtr<UCampusDoorComponent> Loop2CabinetDoorComponent;

	UPROPERTY()
	TObjectPtr<AActor> HallwayTeacherTrapDoorActor;

	UPROPERTY()
	TObjectPtr<UCampusDoorComponent> HallwayTeacherTrapDoorComponent;

	UPROPERTY()
	TObjectPtr<AActor> HallwayExitMarkerActor;

	UPROPERTY()
	TObjectPtr<UBoxComponent> HallwayExitZoneComponent;

	UPROPERTY()
	TObjectPtr<UCampusInteractableComponent> HallwayExitInteractable;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Loop2CabinetHintLight;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Loop2LampOffMesh;

	UPROPERTY()
	TObjectPtr<USoundBase> Loop2BreakSound;

	UPROPERTY()
	TObjectPtr<USoundBase> Loop2EarringSound;

	UPROPERTY()
	TObjectPtr<USoundBase> Loop2LampFlashSound;

	UPROPERTY()
	TObjectPtr<USoundBase> Loop2BgmLayer1Sound;

	UPROPERTY()
	TObjectPtr<USoundBase> Loop2BgmLayer2Sound;

	UPROPERTY()
	TObjectPtr<USoundBase> Loop2BgmLayer3Sound;

	UPROPERTY()
	TObjectPtr<USoundBase> Loop1ExamStartBellSound;

	UPROPERTY()
	TObjectPtr<USoundBase> Loop1ExamEndBellSound;

	UPROPERTY()
	TObjectPtr<USoundBase> Loop1ExamWritingSound;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Loop2EarringAudioComponent;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Loop2BgmLayer1AudioComponent;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Loop2BgmLayer2AudioComponent;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Loop2BgmLayer3AudioComponent;

	UPROPERTY()
	FVector CachedPlayerStartLocation;

	UPROPERTY()
	FRotator CachedPlayerStartRotation;

	UPROPERTY()
	bool bHasCachedPlayerStart = false;

	TMap<TWeakObjectPtr<ULightComponent>, FCampusCachedLightState> CachedLightStates;
	TMap<TWeakObjectPtr<USkyLightComponent>, FCampusCachedSkyLightState> CachedSkyLightStates;
	TArray<FCampusLoop2LampLight> Loop2LampLights;

	FTimerHandle TeacherResetTimerHandle;
	FTimerHandle TeacherSweepTimerHandle;
	FTimerHandle HallwayTeacherTrapTriggerTimerHandle;
	FTimerHandle TeacherDebugCameraRestoreTimerHandle;
	FTimerHandle Loop2LampFlickerTimerHandle;
	FTimerHandle Loop2BgmTimerHandle;
	FTimerHandle Loop1ExamTransitionTimerHandle;
	FRotator TeacherBaseRotation = FRotator::ZeroRotator;
	float TeacherVisionActivatedTime = 0.0f;
	float TeacherSuspicion = 0.0f;
	float LastTeacherSuspicionUpdateTime = 0.0f;
	float TeacherResetQueuedTime = 0.0f;
	float LastTeacherDiagnosticsLogTime = 0.0f;
	FVector HallwayTeacherPatrolBaseLocation = FVector::ZeroVector;
	FVector LastTeacherSweepEndLocation = FVector::ZeroVector;
	FRotator LastTeacherSweepEndRotation = FRotator::ZeroRotator;
	FVector TeacherSweepFrameStartLocation = FVector::ZeroVector;
	FVector LastTeacherHeadLocation = FVector::ZeroVector;
	FVector LastTeacherPivotLocation = FVector::ZeroVector;
	FVector LastTeacherBeamLocation = FVector::ZeroVector;
	FVector LastTeacherMeshBoundsOrigin = FVector::ZeroVector;
	FTransform Loop2PasswordNoteInitialTransform = FTransform::Identity;
	FTransform Loop2PlacedKeyInitialTransform = FTransform::Identity;
	FRotator LastTeacherHeadRotation = FRotator::ZeroRotator;
	FRotator LastTeacherPivotRotation = FRotator::ZeroRotator;
	FRotator LastTeacherBeamRotation = FRotator::ZeroRotator;
	float LastTeacherSweepEndTime = 0.0f;
	float LastTeacherVisualDiagnosticsTime = 0.0f;
	uint64 LastTeacherSweepFrameCounter = 0;
	uint64 LastTeacherProcessedFrameCounter = 0;
	int32 TeacherSweepsThisFrame = 0;
	bool bTeacherPatrolMovingForward = true;
	bool bTeacherCurrentlySeesPlayer = false;
	bool bTeacherResetQueued = false;
	bool bLoop2CrouchHintShown = false;
	bool bLoop2BreakSoundPlayed = false;
	bool bLoop2BgmLayer2Active = false;
	bool bLoop2BgmLayer3Active = false;
	bool bLoop2BgmLayer1FadingOut = false;
	float Loop2BgmLayer1CurrentVolume = 0.0f;
	float Loop2BgmLayer2CurrentVolume = 0.0f;
	float Loop2BgmLayer3CurrentVolume = 0.0f;
	double Loop2BgmLoopStartTime = 0.0;
	float Loop2BgmLoopDuration = 0.0f;
	bool bHallwayTeacherTrapActive = false;
	bool bHallwayTeacherTrapLatched = false;
	bool bHallwayEndingShown = false;
	bool bLoop2TeacherVisionActive = false;
	bool bHasLastTeacherSweepEndTransform = false;
	bool bHasLastTeacherVisualDiagnostics = false;
	bool bTeacherDebugScreenshotRequested = false;
	bool bHasLoop2PasswordNoteInitialTransform = false;
	bool bHasLoop2PlacedKeyInitialTransform = false;

	bool bStarted = false;
};
