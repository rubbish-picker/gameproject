#include "CampusLoop1RuntimeSubsystem.h"

#include "CampusLoop1ExamWidget.h"
#include "CampusChaserCharacter.h"
#include "CampusDoorComponent.h"
#include "CampusHorrorPlayerCharacter.h"
#include "CampusInteractableComponent.h"
#include "CampusInventoryComponent.h"
#include "CampusLoopStateSubsystem.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "CampusPickupComponent.h"
#include "CampusVisionDetectorComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/SkeletalMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

namespace
{
TAutoConsoleVariable<int32> CVarCampusDebugSkipLoop1(
	TEXT("campus.DebugSkipLoop1"),
	0,
	TEXT("Set to 1 to start classroom directly in loop2 for local debugging."),
	ECVF_Default);

constexpr int32 CampusLoop1StepCount = 6;
constexpr float CampusLoop1TimeLimitSeconds = 40.0f;
const TCHAR* CampusLoop1SpawnMarkerName = TEXT("Loop1SpawnHelper");
const TCHAR* CampusLoop1DeskLookMarkerName = TEXT("Loop1DeskLookHelper");
const TCHAR* CampusLoop2SpawnMarkerName = TEXT("Loop2SpawnHelper");
const TCHAR* CampusLoop2DeskLookMarkerName = TEXT("Loop2LookHelper");
const TCHAR* CampusLoop1OverheadCameraName = TEXT("Loop1OverheadCamera");
const FVector CampusLoop1StartLocation(290.0f, 160.0f, 92.0f);
const FVector CampusLoop1DeskFocus(350.0f, 160.0f, 115.0f);
const FVector CampusLoop1SeatedLocation(290.0f, 160.0f, 92.0f);
const FVector CampusLoop1AfterExamLocation(290.0f, 160.0f, 92.0f);
const TCHAR* CampusLoop2PlacedKeyLabel = TEXT("SM_Keys_c");
const FName CampusLoop2PasswordNoteItemId(TEXT("PasswordNote"));
const FName CampusLoop2ClassroomKeyItemId(TEXT("ClassroomKey"));
const TCHAR* CampusLoop2PasswordNoteActorName = TEXT("CampusLoop2PasswordNote");
const TCHAR* CampusLoop2PasswordNoteMeshPath = TEXT("/Game/VOL19_Office/Meshes/LP/SM_Stationary_Set_01w.SM_Stationary_Set_01w");
const TCHAR* CampusLoop2CabinetDoorLabel = TEXT("SM_Podium_02_Door3");
const FVector CampusLoop2PasswordNoteLocation(505.0f, 220.0f, 4.0f);
const FRotator CampusLoop2PasswordNoteRotation(0.0f, 22.0f, 0.0f);
const FVector CampusLoop2PasswordNoteScale(1.65f, 1.65f, 1.65f);
const FVector CampusLoop2CabinetDoorClosedLocation(-622.0f, 269.0f, 98.0f);
const FRotator CampusLoop2CabinetDoorClosedRotation(0.0f, -90.0f, 0.0f);
const FVector CampusLoop2CabinetKeyLocation(-652.0f, 286.0f, 4.0f);
const FRotator CampusLoop2CabinetKeyRotation(0.0f, -35.0f, 0.0f);
const FVector CampusLoop2CabinetKeyScale(1.2f, 1.2f, 1.2f);
constexpr float CampusLoop2PickupFloorZ = 2.0f;
const TCHAR* CampusLoop2DoorLabels[] = { TEXT("Door_01_SM"), TEXT("Door_01_SM2") };
const FName CampusLoop2HallwayLevelName(TEXT("/Game/zoulang"));
const FLinearColor CampusLoop2LightColor(1.0f, 0.07f, 0.025f, 1.0f);
constexpr float CampusLoop2LightIntensityMultiplier = 0.48f;
const FLinearColor CampusLoop2AmbientColor(0.70f, 0.045f, 0.035f, 1.0f);
const FLinearColor CampusLoop2PracticalLightColor(1.0f, 0.20f, 0.07f, 1.0f);
const FLinearColor CampusLoop2DangerLightColor(1.0f, 0.04f, 0.015f, 1.0f);
const FName CampusTraversalCollisionComponentName(TEXT("CampusTraversalCollision"));
const TCHAR* CampusLoop2TeacherActorName = TEXT("Loop2TeacherActor");
const TCHAR* CampusLoop2TeacherMeshPath = TEXT("/Game/Characters/Teacher/SK_Teacher.SK_Teacher");
const TCHAR* CampusLoop2TeacherLookAroundAnimPath = TEXT("/Game/Characters/Teacher/A_Teacher_Look_Around.A_Teacher_Look_Around");
const TCHAR* CampusLoop2TeacherVisionConeMeshPath = TEXT("/Engine/BasicShapes/Cone.Cone");
const TCHAR* CampusLoop2TeacherVisionConeMaterialPath = TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_SimpleGlow.M_SimpleGlow");
const FVector CampusLoop2TeacherLocation(845.0f, 80.0f, 2.0f);
const FRotator CampusLoop2TeacherRotation(0.0f, 180.0f, 0.0f);
const FVector CampusLoop2TeacherScale(1.0f, 1.0f, 1.0f);
const FRotator CampusLoop2TeacherVisionBaseRelativeRotation(-7.5f, 0.0f, 0.0f);
constexpr float CampusLoop2TeacherDetectionDistance = 1150.0f;
constexpr float CampusLoop2TeacherHorizontalAngle = 70.0f;
constexpr float CampusLoop2TeacherVerticalAngle = 52.0f;
constexpr float CampusLoop2TeacherEyeHeightOffset = 152.0f;
constexpr float CampusLoop2TeacherDetectionInterval = 0.08f;
constexpr float CampusLoop2TeacherSweepYawDegrees = 42.0f;
constexpr float CampusLoop2TeacherSweepSpeedDegreesPerSecond = 24.0f;
const float CampusLoop2TeacherConeLengthScale = CampusLoop2TeacherDetectionDistance / 100.0f;
const float CampusLoop2TeacherConeRadiusScale = CampusLoop2TeacherDetectionDistance * FMath::Tan(FMath::DegreesToRadians(CampusLoop2TeacherHorizontalAngle * 0.5f)) / 50.0f;
constexpr float CampusLoop2TeacherInitialGraceSeconds = 1.5f;
constexpr float CampusLoop2TeacherResetDelaySeconds = 0.6f;
constexpr float CampusLoop2TeacherSuspicionGainPerSecond = 0.46f;
constexpr float CampusLoop2TeacherSuspicionLossPerSecond = 0.32f;
constexpr float CampusLoop2TeacherSuspicionFadeOutThreshold = 0.015f;
const FLinearColor CampusLoop3LightColor(0.72f, 0.78f, 0.92f, 1.0f);
constexpr float CampusLoop3LightIntensityMultiplier = 0.92f;

static FRotator CampusRuntimeLookAtYaw(const FVector& From, const FVector& To)
{
	const FVector FlatDirection(To.X - From.X, To.Y - From.Y, 0.0f);
	return FlatDirection.IsNearlyZero() ? FRotator::ZeroRotator : FlatDirection.Rotation();
}

static FRotator CampusRuntimeLookAtView(const FVector& From, const FVector& To)
{
	return (To - From).Rotation();
}

AActor* FindActorByName(UWorld* World, const TCHAR* ActorName)
{
	if (!World || !ActorName)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (Actor && Actor->GetName() == ActorName)
		{
			return Actor;
		}
	}

	return nullptr;
}

FVector ResolveLoop1MarkerLocation(UWorld* World, const TCHAR* ActorName, const FVector& FallbackLocation)
{
	if (AActor* Marker = FindActorByName(World, ActorName))
	{
		return Marker->GetActorLocation();
	}

	return FallbackLocation;
}

FVector ResolveLoop1PawnLocationFromFootPoint(const APawn* Pawn, const FVector& FootPoint)
{
	if (const ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		if (const UCapsuleComponent* CapsuleComponent = Character->GetCapsuleComponent())
		{
			return FootPoint + FVector(0.0f, 0.0f, CapsuleComponent->GetScaledCapsuleHalfHeight());
		}
	}

	return FootPoint;
}

bool CampusActorMatchesAnyToken(const AActor* Actor, const TArray<FString>& Tokens)
{
	if (!Actor)
	{
		return false;
	}

	FString SearchText = Actor->GetName() + TEXT(" ") + Actor->GetActorNameOrLabel();
	if (const UStaticMeshComponent* StaticMeshComponent = Actor->FindComponentByClass<UStaticMeshComponent>())
	{
		if (const UStaticMesh* StaticMesh = StaticMeshComponent->GetStaticMesh())
		{
			SearchText += TEXT(" ");
			SearchText += StaticMesh->GetName();
		}
	}

	for (const FString& Token : Tokens)
	{
		if (SearchText.Contains(Token, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}

	return false;
}
}

void UCampusLoop1RuntimeSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (!ShouldRunInWorld(InWorld) || bStarted)
	{
		return;
	}

	bStarted = true;
	UE_LOG(LogTemp, Log, TEXT("Campus Loop1 runtime started in map %s."), *InWorld.GetMapName());
	if (UGameInstance* GameInstance = InWorld.GetGameInstance())
	{
		if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance->GetSubsystem<UCampusLoopStateSubsystem>())
		{
			LoopSubsystem->OnLoopStateChanged.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoopStateChanged);
			LoopSubsystem->OnLoopStateChanged.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoopStateChanged);
			const FString MapName = InWorld.GetMapName();
			const ECampusLoopState InitialLoopState = LoopSubsystem->GetLoopState();
			CachePlayerStartFromWorld();
			if (MapName.Contains(TEXT("inclassroom")))
			{
				if (CVarCampusDebugSkipLoop1.GetValueOnGameThread() != 0)
				{
					LoopSubsystem->SetLoopState(ECampusLoopState::Loop2_StealthChase);
					return;
				}

				if (InitialLoopState != ECampusLoopState::Loop1_Normal)
				{
					LoopSubsystem->ResetToFirstLoop();
					return;
				}
			}

			ApplyCurrentWorldState(LoopSubsystem->GetLoopState());
		}
	}
}

float UCampusLoop1RuntimeSubsystem::GetTeacherSuspicionRatio() const
{
	return FMath::Clamp(TeacherSuspicion, 0.0f, 1.0f);
}

bool UCampusLoop1RuntimeSubsystem::ShouldShowTeacherSuspicionUI() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	return LoopSubsystem && LoopSubsystem->IsInLoopState(ECampusLoopState::Loop2_StealthChase)
		&& (TeacherSuspicion > CampusLoop2TeacherSuspicionFadeOutThreshold || bTeacherCurrentlySeesPlayer || bTeacherResetQueued);
}

void UCampusLoop1RuntimeSubsystem::StartExam()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0);
	if (!PlayerController)
	{
		return;
	}

	APawn* Pawn = UGameplayStatics::GetPlayerPawn(World, 0);
	if (Pawn)
	{
		const FVector SeatedFootPoint = ResolveLoop1MarkerLocation(World, CampusLoop1SpawnMarkerName, CampusLoop1SeatedLocation);
		const FVector SeatedLocation = ResolveLoop1PawnLocationFromFootPoint(Pawn, SeatedFootPoint);
		const FVector DeskFocusLocation = ResolveLoop1MarkerLocation(World, CampusLoop1DeskLookMarkerName, CampusLoop1DeskFocus);
		const FRotator BodyRotation = CampusRuntimeLookAtYaw(SeatedLocation, DeskFocusLocation);
		const FRotator ViewRotation = CampusRuntimeLookAtView(SeatedLocation + FVector(0.0f, 0.0f, 50.0f), DeskFocusLocation);
		Pawn->SetActorEnableCollision(false);
		Pawn->SetActorLocation(SeatedLocation);
		Pawn->SetActorRotation(BodyRotation);
		if (ACampusHorrorPlayerCharacter* CampusCharacter = Cast<ACampusHorrorPlayerCharacter>(Pawn))
		{
			CampusCharacter->SetExamSeatedCamera(true);
		}
		if (AController* Controller = Pawn->GetController())
		{
			Controller->SetControlRotation(ViewRotation);
		}
		SetLoop1CameraView();
		UE_LOG(LogTemp, Log, TEXT("Campus Loop1 seated player at %s body=%s view=%s desk=%s."),
			*SeatedLocation.ToString(), *BodyRotation.ToString(), *ViewRotation.ToString(), *DeskFocusLocation.ToString());
	}

	if (ActiveWidget)
	{
		ActiveWidget->RemoveFromParent();
		ActiveWidget = nullptr;
	}

	ActiveWidget = CreateWidget<UCampusLoop1ExamWidget>(PlayerController, UCampusLoop1ExamWidget::StaticClass());
	if (!ActiveWidget)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("Campus Loop1 exam widget created."));
	ActiveWidget->OnExamCompleted.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleExamCompleted);
	ActiveWidget->OnExamFailed.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleExamFailed);
	ActiveWidget->AddToViewport(80);
	ActiveWidget->StartExam(CampusLoop1StepCount, CampusLoop1TimeLimitSeconds);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ActiveWidget->TakeWidget());
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
	PlayerController->SetIgnoreMoveInput(true);
	PlayerController->SetIgnoreLookInput(true);
}

void UCampusLoop1RuntimeSubsystem::HandleExamCompleted()
{
	if (ActiveWidget)
	{
		ActiveWidget->RemoveFromParent();
		ActiveWidget = nullptr;
	}

	if (UWorld* World = GetWorld())
	{
		if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(World, 0))
		{
			const FVector AfterExamFootPoint = ResolveLoop1MarkerLocation(World, CampusLoop2SpawnMarkerName, CampusLoop1AfterExamLocation);
			const FVector AfterExamLocation = ResolveLoop1PawnLocationFromFootPoint(Pawn, AfterExamFootPoint);
			const FVector DeskFocusLocation = ResolveLoop1MarkerLocation(World, CampusLoop2DeskLookMarkerName, CampusLoop1DeskFocus);
			const FRotator BodyRotation = CampusRuntimeLookAtYaw(AfterExamLocation, DeskFocusLocation);
			const FRotator ViewRotation = CampusRuntimeLookAtView(AfterExamLocation + FVector(0.0f, 0.0f, 50.0f), DeskFocusLocation);
			Pawn->SetActorEnableCollision(true);
			Pawn->SetActorLocation(AfterExamLocation, false, nullptr, ETeleportType::TeleportPhysics);
			Pawn->SetActorRotation(BodyRotation);
			if (AController* Controller = Pawn->GetController())
			{
				Controller->SetControlRotation(ViewRotation);
			}
			UE_LOG(LogTemp, Log, TEXT("Campus Loop1 exam completed player release at %s body=%s view=%s."),
				*AfterExamLocation.ToString(), *BodyRotation.ToString(), *ViewRotation.ToString());
		}

		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance->GetSubsystem<UCampusLoopStateSubsystem>())
			{
				LoopSubsystem->SetLoopState(ECampusLoopState::Loop2_StealthChase);
			}
		}

		RestoreGameInput();
	}
}

void UCampusLoop1RuntimeSubsystem::HandleExamFailed()
{
	if (ActiveWidget)
	{
		ActiveWidget->RemoveFromParent();
		ActiveWidget = nullptr;
	}

	ResetPlayerToLoopStart();
	StartExam();
}

void UCampusLoop1RuntimeSubsystem::HandleLoopStateChanged(ECampusLoopState OldState, ECampusLoopState NewState)
{
	(void)OldState;
	ApplyCurrentWorldState(NewState);
}

void UCampusLoop1RuntimeSubsystem::HandleLoop2CabinetOpened(AActor* InteractingActor)
{
	(void)InteractingActor;
	RefreshLoop2PlacedKeyAvailability();
}

bool UCampusLoop1RuntimeSubsystem::ShouldRunInWorld(const UWorld& InWorld) const
{
	if (InWorld.WorldType != EWorldType::PIE && InWorld.WorldType != EWorldType::Game)
	{
		return false;
	}

	const FString MapName = InWorld.GetMapName();
	return MapName.Contains(TEXT("inclassroom")) || MapName.Contains(TEXT("zoulang"));
}

void UCampusLoop1RuntimeSubsystem::CachePlayerStartFromWorld()
{
	UWorld* World = GetWorld();
	APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!Pawn)
	{
		return;
	}

	CachedPlayerStartLocation = Pawn->GetActorLocation();
	CachedPlayerStartRotation = Pawn->GetActorRotation();
	bHasCachedPlayerStart = true;
}

void UCampusLoop1RuntimeSubsystem::ApplyCurrentWorldState(ECampusLoopState LoopState)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!bHasCachedPlayerStart)
	{
		CachePlayerStartFromWorld();
	}

	const FString MapName = World->GetMapName();
	if (MapName.Contains(TEXT("inclassroom")))
	{
		ApplyClassroomTraversalCollision();
		switch (LoopState)
		{
		case ECampusLoopState::Loop1_Normal:
			StopActiveChaser();
			DisableLoop2TeacherVision();
			RestoreBaseLighting();
			ResetPlayerToLoopStart();
			World->GetTimerManager().SetTimerForNextTick(this, &UCampusLoop1RuntimeSubsystem::StartExam);
			break;
		case ECampusLoopState::Loop2_StealthChase:
			StopActiveChaser();
			EnsureLoop2Actors();
			EnsureLoop2TeacherVision();
			ApplyLoop2LightingPreset();
			RestoreGameInput();
			break;
		case ECampusLoopState::Loop3_DreamBreak:
			StopActiveChaser();
			DisableLoop2TeacherVision();
			ApplyLightingPreset(CampusLoop3LightColor, CampusLoop3LightIntensityMultiplier);
			RestoreGameInput();
			break;
		default:
			break;
		}
		return;
	}

	if (MapName.Contains(TEXT("zoulang")))
	{
		switch (LoopState)
		{
		case ECampusLoopState::Loop1_Normal:
			StopActiveChaser();
			DisableLoop2TeacherVision();
			RestoreBaseLighting();
			RestoreGameInput();
			break;
		case ECampusLoopState::Loop2_StealthChase:
			DisableLoop2TeacherVision();
			ApplyLoop2LightingPreset();
			StartHallwayEscape();
			RestoreGameInput();
			break;
		case ECampusLoopState::Loop3_DreamBreak:
			StopActiveChaser();
			DisableLoop2TeacherVision();
			ApplyLightingPreset(CampusLoop3LightColor, CampusLoop3LightIntensityMultiplier);
			RestoreGameInput();
			break;
		default:
			break;
		}
	}
}

void UCampusLoop1RuntimeSubsystem::ResetPlayerToLoopStart() const
{
	UWorld* World = GetWorld();
	APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!Pawn)
	{
		return;
	}

	const FVector TargetFootPoint = ResolveLoop1MarkerLocation(World, CampusLoop1SpawnMarkerName, CampusLoop1StartLocation);
	const FVector TargetLocation = ResolveLoop1PawnLocationFromFootPoint(Pawn, TargetFootPoint);
	const FVector DeskFocusLocation = ResolveLoop1MarkerLocation(World, CampusLoop1DeskLookMarkerName, CampusLoop1DeskFocus);
	const FRotator BodyRotation = CampusRuntimeLookAtYaw(TargetLocation, DeskFocusLocation);
	const FRotator ViewRotation = CampusRuntimeLookAtView(TargetLocation + FVector(0.0f, 0.0f, 50.0f), DeskFocusLocation);
	Pawn->SetActorEnableCollision(true);
	Pawn->SetActorLocation(TargetLocation);
	Pawn->SetActorRotation(BodyRotation);
	if (ACampusHorrorPlayerCharacter* CampusCharacter = Cast<ACampusHorrorPlayerCharacter>(Pawn))
	{
		CampusCharacter->SetExamSeatedCamera(false);
	}
	if (AController* Controller = Pawn->GetController())
	{
		Controller->SetControlRotation(ViewRotation);
	}
}

void UCampusLoop1RuntimeSubsystem::ResetPlayerFromTeacherVision()
{
	bTeacherResetQueued = false;

	UWorld* World = GetWorld();
	APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!Pawn)
	{
		return;
	}

	const FVector TargetFootPoint = ResolveLoop1MarkerLocation(World, CampusLoop2SpawnMarkerName, CampusLoop1AfterExamLocation);
	const FVector TargetLocation = ResolveLoop1PawnLocationFromFootPoint(Pawn, TargetFootPoint);
	const FVector DeskFocusLocation = ResolveLoop1MarkerLocation(World, CampusLoop2DeskLookMarkerName, CampusLoop1DeskFocus);
	const FRotator BodyRotation = CampusRuntimeLookAtYaw(TargetLocation, DeskFocusLocation);
	const FRotator ViewRotation = CampusRuntimeLookAtView(TargetLocation + FVector(0.0f, 0.0f, 50.0f), DeskFocusLocation);
	Pawn->SetActorEnableCollision(true);
	Pawn->SetActorLocation(TargetLocation, false, nullptr, ETeleportType::TeleportPhysics);
	Pawn->SetActorRotation(BodyRotation);
	if (ACampusHorrorPlayerCharacter* CampusCharacter = Cast<ACampusHorrorPlayerCharacter>(Pawn))
	{
		CampusCharacter->SetExamSeatedCamera(false);
		CampusCharacter->SetSprinting(false);
	}
	if (AController* Controller = Pawn->GetController())
	{
		Controller->SetControlRotation(ViewRotation);
	}

	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
	{
		if (APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager)
		{
			CameraManager->StartCameraFade(0.85f, 0.0f, 0.35f, CampusLoop2DangerLightColor, false, false);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::StopActiveChaser()
{
	if (ActiveChaser)
	{
		ActiveChaser->Destroy();
		ActiveChaser = nullptr;
	}
}

void UCampusLoop1RuntimeSubsystem::SetLoop1CameraView() const
{
	UWorld* World = GetWorld();
	APlayerController* PlayerController = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	if (!PlayerController)
	{
		return;
	}

	if (AActor* CameraActor = FindActorByName(World, CampusLoop1OverheadCameraName))
	{
		PlayerController->SetViewTargetWithBlend(CameraActor, 0.15f);
	}
}

void UCampusLoop1RuntimeSubsystem::RestorePlayerCameraView() const
{
	UWorld* World = GetWorld();
	APlayerController* PlayerController = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!PlayerController || !Pawn)
	{
		return;
	}

	PlayerController->SetViewTargetWithBlend(Pawn, 0.15f);
}

void UCampusLoop1RuntimeSubsystem::CacheLightState(ULightComponent* LightComponent)
{
	if (!LightComponent)
	{
		return;
	}

	const TWeakObjectPtr<ULightComponent> LightKey(LightComponent);
	if (CachedLightStates.Contains(LightKey))
	{
		return;
	}

	FCampusCachedLightState& CachedState = CachedLightStates.Add(LightKey);
	CachedState.LightColor = LightComponent->GetLightColor();
	CachedState.Intensity = LightComponent->Intensity;
	CachedState.Mobility = LightComponent->Mobility;
}

void UCampusLoop1RuntimeSubsystem::CacheSkyLightState(USkyLightComponent* SkyLightComponent)
{
	if (!SkyLightComponent)
	{
		return;
	}

	const TWeakObjectPtr<USkyLightComponent> SkyLightKey(SkyLightComponent);
	if (CachedSkyLightStates.Contains(SkyLightKey))
	{
		return;
	}

	FCampusCachedSkyLightState& CachedState = CachedSkyLightStates.Add(SkyLightKey);
	CachedState.LightColor = SkyLightComponent->GetLightColor();
	CachedState.Intensity = SkyLightComponent->Intensity;
	CachedState.Mobility = SkyLightComponent->Mobility;
}

void UCampusLoop1RuntimeSubsystem::RestoreBaseLighting()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		TArray<USkyLightComponent*> SkyLightComponents;
		Actor->GetComponents<USkyLightComponent>(SkyLightComponents);
		for (USkyLightComponent* SkyLightComponent : SkyLightComponents)
		{
			if (!SkyLightComponent)
			{
				continue;
			}

			CacheSkyLightState(SkyLightComponent);
			const TWeakObjectPtr<USkyLightComponent> SkyLightKey(SkyLightComponent);
			const FCampusCachedSkyLightState* CachedState = CachedSkyLightStates.Find(SkyLightKey);
			if (!CachedState)
			{
				continue;
			}

			SkyLightComponent->SetMobility(CachedState->Mobility);
			SkyLightComponent->SetLightColor(CachedState->LightColor);
			SkyLightComponent->SetIntensity(CachedState->Intensity);
		}

		TArray<ULightComponent*> LightComponents;
		Actor->GetComponents<ULightComponent>(LightComponents);
		for (ULightComponent* LightComponent : LightComponents)
		{
			if (!LightComponent)
			{
				continue;
			}

			CacheLightState(LightComponent);
			const TWeakObjectPtr<ULightComponent> LightKey(LightComponent);
			const FCampusCachedLightState* CachedState = CachedLightStates.Find(LightKey);
			if (!CachedState)
			{
				continue;
			}

			LightComponent->SetMobility(CachedState->Mobility);
			LightComponent->SetLightColor(CachedState->LightColor);
			LightComponent->SetIntensity(CachedState->Intensity);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::ApplyLightingPreset(const FLinearColor& LightColor, float IntensityMultiplier)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		TArray<ULightComponent*> LightComponents;
		Actor->GetComponents<ULightComponent>(LightComponents);
		for (ULightComponent* LightComponent : LightComponents)
		{
			if (!LightComponent)
			{
				continue;
			}

			CacheLightState(LightComponent);
			const TWeakObjectPtr<ULightComponent> LightKey(LightComponent);
			const FCampusCachedLightState* CachedState = CachedLightStates.Find(LightKey);
			if (!CachedState)
			{
				continue;
			}

			LightComponent->SetMobility(EComponentMobility::Movable);
			const FLinearColor GradedLightColor = CachedState->LightColor * 0.55f + LightColor * 0.45f;
			LightComponent->SetLightColor(GradedLightColor);
			LightComponent->SetIntensity(CachedState->Intensity * IntensityMultiplier);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::ApplyLoop2LightingPreset()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		TArray<USkyLightComponent*> SkyLightComponents;
		Actor->GetComponents<USkyLightComponent>(SkyLightComponents);
		for (USkyLightComponent* SkyLightComponent : SkyLightComponents)
		{
			if (!SkyLightComponent)
			{
				continue;
			}

			CacheSkyLightState(SkyLightComponent);
			const TWeakObjectPtr<USkyLightComponent> SkyLightKey(SkyLightComponent);
			const FCampusCachedSkyLightState* CachedState = CachedSkyLightStates.Find(SkyLightKey);
			if (!CachedState)
			{
				continue;
			}

			SkyLightComponent->SetMobility(EComponentMobility::Movable);
			SkyLightComponent->SetLightColor(CampusLoop2AmbientColor);
			SkyLightComponent->SetIntensity(CachedState->Intensity * 0.32f);
		}

		TArray<ULightComponent*> LightComponents;
		Actor->GetComponents<ULightComponent>(LightComponents);
		for (ULightComponent* LightComponent : LightComponents)
		{
			if (!LightComponent || LightComponent == LoopTeacherVisionBeam)
			{
				continue;
			}

			CacheLightState(LightComponent);
			const TWeakObjectPtr<ULightComponent> LightKey(LightComponent);
			const FCampusCachedLightState* CachedState = CachedLightStates.Find(LightKey);
			if (!CachedState)
			{
				continue;
			}

			LightComponent->SetMobility(EComponentMobility::Movable);
			if (Cast<UDirectionalLightComponent>(LightComponent))
			{
				const FLinearColor RedKeyLight = CachedState->LightColor * 0.15f + CampusLoop2LightColor * 0.85f;
				LightComponent->SetLightColor(RedKeyLight);
				LightComponent->SetIntensity(CachedState->Intensity * 0.42f);
			}
			else if (Cast<USpotLightComponent>(LightComponent))
			{
				const FLinearColor PracticalColor = CachedState->LightColor * 0.20f + CampusLoop2PracticalLightColor * 0.80f;
				LightComponent->SetLightColor(PracticalColor);
				LightComponent->SetIntensity(CachedState->Intensity * 0.68f);
			}
			else if (Cast<UPointLightComponent>(LightComponent))
			{
				const FLinearColor PracticalColor = CachedState->LightColor * 0.20f + CampusLoop2LightColor * 0.80f;
				LightComponent->SetLightColor(PracticalColor);
				LightComponent->SetIntensity(CachedState->Intensity * 0.50f);
			}
			else
			{
				const FLinearColor GradedLightColor = CachedState->LightColor * 0.25f + CampusLoop2LightColor * 0.75f;
				LightComponent->SetLightColor(GradedLightColor);
				LightComponent->SetIntensity(CachedState->Intensity * CampusLoop2LightIntensityMultiplier);
			}
		}
	}
}

void UCampusLoop1RuntimeSubsystem::ApplyClassroomTraversalCollision() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const TArray<FString> PawnIgnoredClutterTokens = {
		TEXT("Chair_"),
		TEXT("SM_Office_Supplies"),
		TEXT("SM_Stationary"),
		TEXT("Book"),
		TEXT("Paper")
	};

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!CampusActorMatchesAnyToken(Actor, PawnIgnoredClutterTokens))
		{
			continue;
		}

		TArray<UPrimitiveComponent*> PrimitiveComponents;
		Actor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
		FVector BoundsOrigin = Actor->GetActorLocation();
		FVector BoundsExtent = FVector::ZeroVector;
		Actor->GetActorBounds(false, BoundsOrigin, BoundsExtent);
		for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
		{
			if (!PrimitiveComponent)
			{
				continue;
			}

			PrimitiveComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		}

		UBoxComponent* TraversalCollision = nullptr;
		TArray<UBoxComponent*> BoxComponents;
		Actor->GetComponents<UBoxComponent>(BoxComponents);
		for (UBoxComponent* BoxComponent : BoxComponents)
		{
			if (BoxComponent && BoxComponent->GetFName() == CampusTraversalCollisionComponentName)
			{
				TraversalCollision = BoxComponent;
				break;
			}
		}

		if (!TraversalCollision)
		{
			TraversalCollision = NewObject<UBoxComponent>(Actor, CampusTraversalCollisionComponentName);
			TraversalCollision->RegisterComponent();
			Actor->AddInstanceComponent(TraversalCollision);
		}

		if (TraversalCollision)
		{
			TraversalCollision->SetMobility(EComponentMobility::Movable);
			TraversalCollision->AttachToComponent(Actor->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
			TraversalCollision->SetWorldLocation(BoundsOrigin);
			const FVector TraversalExtent(
				FMath::Clamp(BoundsExtent.X * 0.46f, 5.0f, 30.0f),
				FMath::Clamp(BoundsExtent.Y * 0.46f, 5.0f, 30.0f),
				FMath::Clamp(BoundsExtent.Z * 0.72f, 4.0f, 72.0f));
			TraversalCollision->SetBoxExtent(TraversalExtent, false);
			TraversalCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			TraversalCollision->SetCollisionObjectType(ECC_WorldStatic);
			TraversalCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
			TraversalCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			TraversalCollision->SetGenerateOverlapEvents(false);
			TraversalCollision->SetHiddenInGame(true);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::RestoreGameInput() const
{
	UWorld* World = GetWorld();
	APlayerController* PlayerController = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	if (!PlayerController)
	{
		return;
	}

	PlayerController->SetInputMode(FInputModeGameOnly());
	PlayerController->bShowMouseCursor = false;
	PlayerController->SetIgnoreMoveInput(false);
	PlayerController->SetIgnoreLookInput(false);
	RestorePlayerCameraView();

	if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(World, 0))
	{
		if (ACampusHorrorPlayerCharacter* CampusCharacter = Cast<ACampusHorrorPlayerCharacter>(Pawn))
		{
			CampusCharacter->SetExamSeatedCamera(false);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2Actors()
{
	EnsureLoop2PasswordNoteInteraction();
	EnsureLoop2CabinetInteraction();
	EnsureLoop2PlacedKeyInteraction();
	RefreshLoop2PlacedKeyAvailability();
	EnsureLoop2PlacedDoorInteractions();
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2PasswordNoteInteraction()
{
	if (PlayerHasLoop2Item(CampusLoop2PasswordNoteItemId))
	{
		if (AActor* ExistingNote = FindLoop2PasswordNoteActor())
		{
			ExistingNote->Destroy();
		}
		Loop2PasswordNoteActor = nullptr;
		Loop2PasswordNoteInteractable = nullptr;
		Loop2PasswordNotePickup = nullptr;
		return;
	}

	Loop2PasswordNoteActor = FindLoop2PasswordNoteActor();
	if (!Loop2PasswordNoteActor)
	{
		UWorld* World = GetWorld();
		UStaticMesh* NoteMesh = LoadObject<UStaticMesh>(nullptr, CampusLoop2PasswordNoteMeshPath);
		if (!World || !NoteMesh)
		{
			return;
		}

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Name = FName(CampusLoop2PasswordNoteActorName);
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* NoteMeshActor = World->SpawnActor<AStaticMeshActor>(CampusLoop2PasswordNoteLocation, CampusLoop2PasswordNoteRotation, SpawnParameters);
		if (!NoteMeshActor)
		{
			return;
		}

		Loop2PasswordNoteActor = NoteMeshActor;
		NoteMeshActor->SetActorScale3D(CampusLoop2PasswordNoteScale);
		if (UStaticMeshComponent* MeshComponent = NoteMeshActor->GetStaticMeshComponent())
		{
			MeshComponent->SetMobility(EComponentMobility::Movable);
			MeshComponent->SetStaticMesh(NoteMesh);
			MeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
			MeshComponent->SetGenerateOverlapEvents(false);
		}
	}

	Loop2PasswordNoteActor->SetActorHiddenInGame(false);
	Loop2PasswordNoteActor->SetActorEnableCollision(true);
	PlaceActorVisualBottomAtFloor(Loop2PasswordNoteActor, CampusLoop2PasswordNoteLocation, CampusLoop2PasswordNoteRotation, CampusLoop2PasswordNoteScale, CampusLoop2PickupFloorZ);

	Loop2PasswordNoteInteractable = Loop2PasswordNoteActor->FindComponentByClass<UCampusInteractableComponent>();
	if (!Loop2PasswordNoteInteractable)
	{
		Loop2PasswordNoteInteractable = NewObject<UCampusInteractableComponent>(Loop2PasswordNoteActor, TEXT("Loop2PasswordNoteInteractable"));
		Loop2PasswordNoteInteractable->RegisterComponent();
		Loop2PasswordNoteActor->AddInstanceComponent(Loop2PasswordNoteInteractable);
	}

	if (Loop2PasswordNoteInteractable)
	{
		Loop2PasswordNoteInteractable->InteractionText = NSLOCTEXT("CampusHorror", "PasswordNotePickupInteractionText", "拾取纸条");
		Loop2PasswordNoteInteractable->bCanInteract = true;
		Loop2PasswordNoteInteractable->bRestrictToLoopState = true;
		Loop2PasswordNoteInteractable->RequiredLoopState = ECampusLoopState::Loop2_StealthChase;
	}

	Loop2PasswordNotePickup = Loop2PasswordNoteActor->FindComponentByClass<UCampusPickupComponent>();
	if (!Loop2PasswordNotePickup)
	{
		Loop2PasswordNotePickup = NewObject<UCampusPickupComponent>(Loop2PasswordNoteActor, TEXT("Loop2PasswordNotePickup"));
		Loop2PasswordNotePickup->bAutoBindInteractable = false;
		Loop2PasswordNotePickup->RegisterComponent();
		Loop2PasswordNoteActor->AddInstanceComponent(Loop2PasswordNotePickup);
	}

	if (Loop2PasswordNotePickup && Loop2PasswordNoteInteractable)
	{
		Loop2PasswordNotePickup->InteractionText = NSLOCTEXT("CampusHorror", "PasswordNotePickupInteractionTextAlt", "拾取纸条");
		Loop2PasswordNotePickup->ItemId = CampusLoop2PasswordNoteItemId;
		Loop2PasswordNotePickup->Count = 1;
		Loop2PasswordNotePickup->bDestroyOwnerAfterPickup = true;
		Loop2PasswordNotePickup->PickupFlyArcHeight = 0.0f;
		Loop2PasswordNotePickup->BindInteractable(Loop2PasswordNoteInteractable);
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2CabinetInteraction()
{
	Loop2CabinetDoorActor = FindLoop2CabinetDoorActor();
	if (!Loop2CabinetDoorActor)
	{
		return;
	}

	Loop2CabinetDoorActor->SetActorHiddenInGame(false);
	Loop2CabinetDoorActor->SetActorEnableCollision(true);

	TArray<USceneComponent*> DoorSceneComponents;
	Loop2CabinetDoorActor->GetComponents<USceneComponent>(DoorSceneComponents);
	for (USceneComponent* SceneComponent : DoorSceneComponents)
	{
		if (SceneComponent)
		{
			SceneComponent->SetMobility(EComponentMobility::Movable);
		}
	}

	if (UStaticMeshComponent* StaticMeshComponent = Loop2CabinetDoorActor->FindComponentByClass<UStaticMeshComponent>())
	{
		StaticMeshComponent->SetMobility(EComponentMobility::Movable);
		StaticMeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
	}

	Loop2CabinetDoorInteractable = Loop2CabinetDoorActor->FindComponentByClass<UCampusInteractableComponent>();
	if (!Loop2CabinetDoorInteractable)
	{
		Loop2CabinetDoorInteractable = NewObject<UCampusInteractableComponent>(Loop2CabinetDoorActor, TEXT("Loop2CabinetDoorInteractable"));
		Loop2CabinetDoorInteractable->RegisterComponent();
		Loop2CabinetDoorActor->AddInstanceComponent(Loop2CabinetDoorInteractable);
	}

	if (Loop2CabinetDoorInteractable)
	{
		Loop2CabinetDoorInteractable->InteractionText = NSLOCTEXT("CampusHorror", "CabinetDoorLockedInteractionText", "需要写有密码的纸条");
		Loop2CabinetDoorInteractable->bCanInteract = true;
		Loop2CabinetDoorInteractable->bRestrictToLoopState = true;
		Loop2CabinetDoorInteractable->RequiredLoopState = ECampusLoopState::Loop2_StealthChase;
	}

	Loop2CabinetDoorComponent = Loop2CabinetDoorActor->FindComponentByClass<UCampusDoorComponent>();
	if (!Loop2CabinetDoorComponent)
	{
		Loop2CabinetDoorComponent = NewObject<UCampusDoorComponent>(Loop2CabinetDoorActor, TEXT("Loop2CabinetDoorComponent"));
		Loop2CabinetDoorComponent->bAutoBindInteractable = false;
		Loop2CabinetDoorComponent->RegisterComponent();
		Loop2CabinetDoorActor->AddInstanceComponent(Loop2CabinetDoorComponent);
	}

	if (Loop2CabinetDoorComponent && Loop2CabinetDoorInteractable)
	{
		if (!Loop2CabinetDoorComponent->bIsOpen)
		{
			Loop2CabinetDoorActor->SetActorLocationAndRotation(CampusLoop2CabinetDoorClosedLocation, CampusLoop2CabinetDoorClosedRotation, false, nullptr, ETeleportType::TeleportPhysics);
		}

		Loop2CabinetDoorComponent->RequiredItemId = CampusLoop2PasswordNoteItemId;
		Loop2CabinetDoorComponent->bConsumeRequiredItem = false;
		Loop2CabinetDoorComponent->bDisableCollisionOnOpen = true;
		Loop2CabinetDoorComponent->bAnimateOwnerOnOpen = true;
		Loop2CabinetDoorComponent->OpenYawDegrees = -92.0f;
		Loop2CabinetDoorComponent->bUseMeshBoundsAsOpenPivot = true;
		Loop2CabinetDoorComponent->BoundsOpenPivotSide = 1.0f;
		Loop2CabinetDoorComponent->OpenTravelDelaySeconds = 0.55f;
		Loop2CabinetDoorComponent->TravelLevelName = NAME_None;
		Loop2CabinetDoorComponent->InteractionText = NSLOCTEXT("CampusHorror", "CabinetDoorOpenInteractionText", "打开柜门");
		Loop2CabinetDoorComponent->LockedInteractionText = NSLOCTEXT("CampusHorror", "CabinetDoorNeedNoteInteractionText", "需要写有密码的纸条");
		Loop2CabinetDoorComponent->OnDoorOpened.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoop2CabinetOpened);
		Loop2CabinetDoorComponent->OnDoorOpened.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoop2CabinetOpened);
		Loop2CabinetDoorComponent->BindInteractable(Loop2CabinetDoorInteractable);
	}

	if (!Loop2CabinetHintLight)
	{
		Loop2CabinetHintLight = NewObject<UPointLightComponent>(Loop2CabinetDoorActor, TEXT("Loop2CabinetHintLight"));
		Loop2CabinetHintLight->SetMobility(EComponentMobility::Movable);
		Loop2CabinetHintLight->SetupAttachment(Loop2CabinetDoorActor->GetRootComponent());
		Loop2CabinetHintLight->RegisterComponent();
		Loop2CabinetDoorActor->AddInstanceComponent(Loop2CabinetHintLight);
	}

	if (Loop2CabinetHintLight)
	{
		Loop2CabinetHintLight->SetRelativeLocation(FVector(-18.0f, 0.0f, 22.0f));
		Loop2CabinetHintLight->SetLightColor(FLinearColor(1.0f, 0.06f, 0.03f, 1.0f));
		Loop2CabinetHintLight->SetIntensity(260.0f);
		Loop2CabinetHintLight->SetAttenuationRadius(120.0f);
		Loop2CabinetHintLight->SetSourceRadius(24.0f);
		Loop2CabinetHintLight->SetCastShadows(false);
		Loop2CabinetHintLight->SetVisibility(true, true);
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2PlacedKeyInteraction()
{
	Loop2PlacedKeyActor = FindLoop2PlacedKeyActor();
	if (!Loop2PlacedKeyActor)
	{
		return;
	}

	Loop2PlacedKeyActor->SetActorHiddenInGame(false);
	Loop2PlacedKeyActor->SetActorEnableCollision(true);
	TArray<USceneComponent*> KeySceneComponents;
	Loop2PlacedKeyActor->GetComponents<USceneComponent>(KeySceneComponents);
	for (USceneComponent* SceneComponent : KeySceneComponents)
	{
		if (SceneComponent)
		{
			SceneComponent->SetMobility(EComponentMobility::Movable);
		}
	}
	PlaceActorVisualBottomAtFloor(Loop2PlacedKeyActor, CampusLoop2CabinetKeyLocation, CampusLoop2CabinetKeyRotation, CampusLoop2CabinetKeyScale, CampusLoop2PickupFloorZ);

	Loop2PlacedKeyInteractable = Loop2PlacedKeyActor->FindComponentByClass<UCampusInteractableComponent>();
	if (!Loop2PlacedKeyInteractable)
	{
		Loop2PlacedKeyInteractable = NewObject<UCampusInteractableComponent>(Loop2PlacedKeyActor, TEXT("Loop2PlacedKeyInteractable"));
		Loop2PlacedKeyInteractable->RegisterComponent();
		Loop2PlacedKeyActor->AddInstanceComponent(Loop2PlacedKeyInteractable);
	}

	if (Loop2PlacedKeyInteractable)
	{
		Loop2PlacedKeyInteractable->InteractionText = NSLOCTEXT("CampusHorror", "PlacedKeyPickupInteractionText", "拾取钥匙");
		Loop2PlacedKeyInteractable->bCanInteract = false;
		Loop2PlacedKeyInteractable->bRestrictToLoopState = true;
		Loop2PlacedKeyInteractable->RequiredLoopState = ECampusLoopState::Loop2_StealthChase;
	}

	Loop2PlacedKeyPickup = Loop2PlacedKeyActor->FindComponentByClass<UCampusPickupComponent>();
	if (!Loop2PlacedKeyPickup)
	{
		Loop2PlacedKeyPickup = NewObject<UCampusPickupComponent>(Loop2PlacedKeyActor, TEXT("Loop2PlacedKeyPickup"));
		Loop2PlacedKeyPickup->bAutoBindInteractable = false;
		Loop2PlacedKeyPickup->RegisterComponent();
		Loop2PlacedKeyActor->AddInstanceComponent(Loop2PlacedKeyPickup);
	}

	if (Loop2PlacedKeyPickup && Loop2PlacedKeyInteractable)
	{
		Loop2PlacedKeyPickup->InteractionText = NSLOCTEXT("CampusHorror", "PlacedKeyPickupInteractionTextAlt", "拾取钥匙");
		Loop2PlacedKeyPickup->ItemId = CampusLoop2ClassroomKeyItemId;
		Loop2PlacedKeyPickup->Count = 1;
		Loop2PlacedKeyPickup->bDestroyOwnerAfterPickup = true;
		Loop2PlacedKeyPickup->PickupFlyArcHeight = 0.0f;
		Loop2PlacedKeyPickup->BindInteractable(Loop2PlacedKeyInteractable);
	}

	RefreshLoop2PlacedKeyAvailability();
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2PlacedDoorInteractions()
{
	TArray<AActor*> DoorActors;
	FindLoop2PlacedDoorActors(DoorActors);
	for (AActor* DoorActor : DoorActors)
	{
		if (!DoorActor)
		{
			continue;
		}

		DoorActor->SetActorHiddenInGame(false);
		DoorActor->SetActorEnableCollision(true);
		TArray<USceneComponent*> DoorSceneComponents;
		DoorActor->GetComponents<USceneComponent>(DoorSceneComponents);
		for (USceneComponent* SceneComponent : DoorSceneComponents)
		{
			if (SceneComponent)
			{
				SceneComponent->SetMobility(EComponentMobility::Movable);
			}
		}

		if (UStaticMeshComponent* StaticMeshComponent = DoorActor->FindComponentByClass<UStaticMeshComponent>())
		{
			StaticMeshComponent->SetMobility(EComponentMobility::Movable);
			StaticMeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
		}

		UCampusInteractableComponent* DoorInteractable = DoorActor->FindComponentByClass<UCampusInteractableComponent>();
		if (!DoorInteractable)
		{
			DoorInteractable = NewObject<UCampusInteractableComponent>(DoorActor, TEXT("Loop2PlacedDoorInteractable"));
			DoorInteractable->RegisterComponent();
			DoorActor->AddInstanceComponent(DoorInteractable);
		}

		if (DoorInteractable)
		{
			DoorInteractable->InteractionText = NSLOCTEXT("CampusHorror", "PlacedDoorInteractionText", "需要钥匙");
			DoorInteractable->bCanInteract = true;
			DoorInteractable->bRestrictToLoopState = true;
			DoorInteractable->RequiredLoopState = ECampusLoopState::Loop2_StealthChase;
		}

		UCampusDoorComponent* DoorComponent = DoorActor->FindComponentByClass<UCampusDoorComponent>();
		if (!DoorComponent)
		{
			DoorComponent = NewObject<UCampusDoorComponent>(DoorActor, TEXT("Loop2PlacedDoorComponent"));
			DoorComponent->bAutoBindInteractable = false;
			DoorComponent->RegisterComponent();
			DoorActor->AddInstanceComponent(DoorComponent);
		}

		if (DoorComponent && DoorInteractable)
		{
			DoorComponent->RequiredItemId = CampusLoop2ClassroomKeyItemId;
			DoorComponent->bConsumeRequiredItem = false;
			DoorComponent->bDisableCollisionOnOpen = true;
			DoorComponent->bAnimateOwnerOnOpen = false;
			DoorComponent->OpenYawDegrees = DoorActor->GetActorNameOrLabel().Contains(TEXT("Door_01_SM2")) ? -92.0f : 92.0f;
			DoorComponent->bUseMeshBoundsAsOpenPivot = true;
			DoorComponent->BoundsOpenPivotSide = DoorActor->GetActorNameOrLabel().Contains(TEXT("Door_01_SM2")) ? 1.0f : -1.0f;
			DoorComponent->OpenTravelDelaySeconds = 0.45f;
			DoorComponent->TravelLevelName = CampusLoop2HallwayLevelName;
			DoorComponent->InteractionText = NSLOCTEXT("CampusHorror", "PlacedDoorOpenInteractionText", "开门");
			DoorComponent->LockedInteractionText = NSLOCTEXT("CampusHorror", "PlacedDoorLockedInteractionText", "需要钥匙");
			DoorComponent->BindInteractable(DoorInteractable);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2TeacherVision()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	LoopTeacherActor = EnsureLoop2TeacherActor();
	if (!LoopTeacherActor)
	{
		return;
	}

	TeacherBaseRotation = LoopTeacherActor->GetActorRotation();
	TeacherCurrentSweepYaw = 0.0f;
	TeacherSweepDirection = 1.0f;
	TeacherVisionActivatedTime = World->TimeSeconds;
	TeacherSuspicion = 0.0f;
	TeacherResetQueuedTime = 0.0f;
	bTeacherCurrentlySeesPlayer = false;
	bTeacherResetQueued = false;
	LoopTeacherActor->SetActorHiddenInGame(false);
	LoopTeacherActor->SetActorEnableCollision(true);
	LoopTeacherVisionPivot = EnsureLoop2TeacherVisionPivot();

	LoopTeacherVisionDetector = LoopTeacherActor->FindComponentByClass<UCampusVisionDetectorComponent>();
	if (!LoopTeacherVisionDetector)
	{
		LoopTeacherVisionDetector = NewObject<UCampusVisionDetectorComponent>(LoopTeacherActor, TEXT("Loop2TeacherVisionDetector"));
		LoopTeacherVisionDetector->bAutoStart = false;
		LoopTeacherVisionDetector->RegisterComponent();
		LoopTeacherActor->AddInstanceComponent(LoopTeacherVisionDetector);
	}

	if (LoopTeacherVisionDetector)
	{
		LoopTeacherVisionDetector->DetectionDistance = CampusLoop2TeacherDetectionDistance;
		LoopTeacherVisionDetector->HorizontalAngleDegrees = CampusLoop2TeacherHorizontalAngle;
		LoopTeacherVisionDetector->VerticalAngleDegrees = CampusLoop2TeacherVerticalAngle;
		LoopTeacherVisionDetector->VisionOriginComponent = LoopTeacherVisionPivot;
		LoopTeacherVisionDetector->EyeHeightOffset = LoopTeacherVisionPivot ? 0.0f : CampusLoop2TeacherEyeHeightOffset;
		LoopTeacherVisionDetector->DetectionInterval = CampusLoop2TeacherDetectionInterval;
		LoopTeacherVisionDetector->bRequireLineOfSight = true;
		LoopTeacherVisionDetector->TraceChannel = ECC_Visibility;
		LoopTeacherVisionDetector->bUseTargetEyePointOnly = false;
		LoopTeacherVisionDetector->CrouchedEyePointLowerAmount = 28.0f;
		LoopTeacherVisionDetector->CrouchedBodySampleHeightAlpha = 0.16f;
		LoopTeacherVisionDetector->OnTargetSpotted.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetSpotted);
		LoopTeacherVisionDetector->OnTargetLost.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetLost);
		LoopTeacherVisionDetector->OnTargetSpotted.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetSpotted);
		LoopTeacherVisionDetector->OnTargetLost.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetLost);
		LoopTeacherVisionDetector->StartDetection();
	}

	if (!LoopTeacherVisionBeam)
	{
		LoopTeacherVisionBeam = NewObject<USpotLightComponent>(LoopTeacherActor, TEXT("Loop2TeacherVisionBeam"));
		LoopTeacherVisionBeam->SetupAttachment(LoopTeacherVisionPivot ? LoopTeacherVisionPivot.Get() : LoopTeacherActor->GetRootComponent());
		LoopTeacherVisionBeam->RegisterComponent();
		LoopTeacherActor->AddInstanceComponent(LoopTeacherVisionBeam);
	}

	if (LoopTeacherVisionBeam)
	{
		if (LoopTeacherVisionPivot)
		{
			LoopTeacherVisionBeam->AttachToComponent(LoopTeacherVisionPivot, FAttachmentTransformRules::KeepRelativeTransform);
		}
		LoopTeacherVisionBeam->SetRelativeLocation(FVector::ZeroVector);
		LoopTeacherVisionBeam->SetRelativeRotation(FRotator::ZeroRotator);
		LoopTeacherVisionBeam->SetMobility(EComponentMobility::Movable);
		LoopTeacherVisionBeam->SetLightColor(CampusLoop2DangerLightColor);
		LoopTeacherVisionBeam->SetIntensity(15500.0f);
		LoopTeacherVisionBeam->SetAttenuationRadius(CampusLoop2TeacherDetectionDistance);
		LoopTeacherVisionBeam->SetInnerConeAngle(FMath::Max(8.0f, CampusLoop2TeacherHorizontalAngle * 0.22f));
		LoopTeacherVisionBeam->SetOuterConeAngle(CampusLoop2TeacherHorizontalAngle * 0.5f);
		LoopTeacherVisionBeam->SetVolumetricScatteringIntensity(3.2f);
		LoopTeacherVisionBeam->SetCastShadows(true);
		LoopTeacherVisionBeam->SetVisibility(true, true);
	}

	if (!LoopTeacherVisionCone)
	{
		LoopTeacherVisionCone = NewObject<UStaticMeshComponent>(LoopTeacherActor, TEXT("Loop2TeacherVisionCone"));
		LoopTeacherVisionCone->SetupAttachment(LoopTeacherVisionPivot ? LoopTeacherVisionPivot.Get() : LoopTeacherActor->GetRootComponent());
		LoopTeacherVisionCone->RegisterComponent();
		LoopTeacherActor->AddInstanceComponent(LoopTeacherVisionCone);
	}

	if (LoopTeacherVisionCone)
	{
		if (LoopTeacherVisionPivot)
		{
			LoopTeacherVisionCone->AttachToComponent(LoopTeacherVisionPivot, FAttachmentTransformRules::KeepRelativeTransform);
		}

		if (!LoopTeacherVisionCone->GetStaticMesh())
		{
			if (UStaticMesh* ConeMesh = LoadObject<UStaticMesh>(nullptr, CampusLoop2TeacherVisionConeMeshPath))
			{
				LoopTeacherVisionCone->SetStaticMesh(ConeMesh);
			}
		}

		if (UMaterialInterface* ConeMaterial = LoadObject<UMaterialInterface>(nullptr, CampusLoop2TeacherVisionConeMaterialPath))
		{
			LoopTeacherVisionCone->SetMaterial(0, ConeMaterial);
		}

		LoopTeacherVisionCone->SetMobility(EComponentMobility::Movable);
		LoopTeacherVisionCone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		LoopTeacherVisionCone->SetGenerateOverlapEvents(false);
		LoopTeacherVisionCone->SetCastShadow(false);
		LoopTeacherVisionCone->SetRelativeLocation(FVector(CampusLoop2TeacherDetectionDistance * 0.5f, 0.0f, 0.0f));
		LoopTeacherVisionCone->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
		LoopTeacherVisionCone->SetRelativeScale3D(FVector(CampusLoop2TeacherConeRadiusScale, CampusLoop2TeacherConeRadiusScale, CampusLoop2TeacherConeLengthScale));
		LoopTeacherVisionCone->SetVisibility(true, true);
	}

	World->GetTimerManager().SetTimer(TeacherSweepTimerHandle, this, &UCampusLoop1RuntimeSubsystem::UpdateLoop2TeacherSweep, 0.02f, true);
}

void UCampusLoop1RuntimeSubsystem::DisableLoop2TeacherVision()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TeacherResetTimerHandle);
		World->GetTimerManager().ClearTimer(TeacherSweepTimerHandle);
	}

	if (LoopTeacherVisionDetector)
	{
		LoopTeacherVisionDetector->StopDetection();
		LoopTeacherVisionDetector->OnTargetSpotted.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetSpotted);
		LoopTeacherVisionDetector->OnTargetLost.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetLost);
	}

	if (LoopTeacherVisionBeam)
	{
		LoopTeacherVisionBeam->SetVisibility(false, true);
	}

	if (LoopTeacherVisionCone)
	{
		LoopTeacherVisionCone->SetVisibility(false, true);
	}

	if (LoopTeacherActor)
	{
		LoopTeacherActor->SetActorRotation(TeacherBaseRotation);
		if (LoopTeacherActor->GetName().Contains(CampusLoop2TeacherActorName) || LoopTeacherActor->GetActorNameOrLabel().Contains(CampusLoop2TeacherActorName))
		{
			LoopTeacherActor->SetActorHiddenInGame(true);
			LoopTeacherActor->SetActorEnableCollision(false);
		}
	}

	if (LoopTeacherVisionPivot)
	{
		LoopTeacherVisionPivot->SetRelativeRotation(CampusLoop2TeacherVisionBaseRelativeRotation);
	}

	TeacherSuspicion = 0.0f;
	TeacherResetQueuedTime = 0.0f;
	bTeacherCurrentlySeesPlayer = false;
	bTeacherResetQueued = false;
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2TeacherSweep()
{
	if (!LoopTeacherActor)
	{
		DisableLoop2TeacherVision();
		return;
	}

	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	if (!LoopSubsystem || !LoopSubsystem->IsInLoopState(ECampusLoopState::Loop2_StealthChase))
	{
		DisableLoop2TeacherVision();
		return;
	}

	const float DeltaTime = World ? World->GetDeltaSeconds() : 0.02f;
	UpdateLoop2TeacherSuspicion(DeltaTime);
	if (bTeacherResetQueued && World && World->TimeSeconds - TeacherResetQueuedTime >= CampusLoop2TeacherResetDelaySeconds + 0.05f)
	{
		ResetPlayerFromTeacherVision();
		return;
	}

	TeacherCurrentSweepYaw += TeacherSweepDirection * CampusLoop2TeacherSweepSpeedDegreesPerSecond * DeltaTime;
	if (TeacherCurrentSweepYaw > CampusLoop2TeacherSweepYawDegrees)
	{
		TeacherCurrentSweepYaw = CampusLoop2TeacherSweepYawDegrees;
		TeacherSweepDirection = -1.0f;
	}
	else if (TeacherCurrentSweepYaw < -CampusLoop2TeacherSweepYawDegrees)
	{
		TeacherCurrentSweepYaw = -CampusLoop2TeacherSweepYawDegrees;
		TeacherSweepDirection = 1.0f;
	}

	if (LoopTeacherVisionPivot)
	{
		LoopTeacherVisionPivot->SetRelativeRotation(CampusLoop2TeacherVisionBaseRelativeRotation + FRotator(0.0f, TeacherCurrentSweepYaw, 0.0f));
	}
	else
	{
		LoopTeacherActor->SetActorRotation(TeacherBaseRotation + FRotator(0.0f, TeacherCurrentSweepYaw, 0.0f));
	}
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2TeacherSuspicion(float DeltaTime)
{
	if (bTeacherResetQueued)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const float CurrentTime = World ? World->TimeSeconds : 0.0f;
	if (CurrentTime - TeacherVisionActivatedTime < CampusLoop2TeacherInitialGraceSeconds)
	{
		TeacherSuspicion = 0.0f;
		return;
	}

	const float ChangeRate = bTeacherCurrentlySeesPlayer ? CampusLoop2TeacherSuspicionGainPerSecond : -CampusLoop2TeacherSuspicionLossPerSecond;
	TeacherSuspicion = FMath::Clamp(TeacherSuspicion + ChangeRate * FMath::Max(DeltaTime, 0.0f), 0.0f, 1.0f);
	if (TeacherSuspicion < 1.0f)
	{
		return;
	}

	bTeacherResetQueued = true;
	TeacherResetQueuedTime = CurrentTime;
	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
	{
		if (APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager)
		{
			CameraManager->StartCameraFade(0.0f, 0.85f, 0.18f, CampusLoop2DangerLightColor, false, true);
		}
	}

	if (UWorld* MutableWorld = GetWorld())
	{
		if (CampusLoop2TeacherResetDelaySeconds <= 0.0f)
		{
			ResetPlayerFromTeacherVision();
		}
		else
		{
			MutableWorld->GetTimerManager().SetTimer(TeacherResetTimerHandle, this, &UCampusLoop1RuntimeSubsystem::ResetPlayerFromTeacherVision, CampusLoop2TeacherResetDelaySeconds, false);
		}
	}
}

AActor* UCampusLoop1RuntimeSubsystem::EnsureLoop2TeacherActor()
{
	if (AActor* ExistingTeacher = FindLoopTeacherActor())
	{
		ExistingTeacher->SetActorLocationAndRotation(CampusLoop2TeacherLocation, CampusLoop2TeacherRotation, false, nullptr, ETeleportType::TeleportPhysics);
		ExistingTeacher->SetActorScale3D(CampusLoop2TeacherScale);
		PlaceActorVisualBottomAtFloor(ExistingTeacher, CampusLoop2TeacherLocation, CampusLoop2TeacherRotation, CampusLoop2TeacherScale, CampusLoop2PickupFloorZ);
		return ExistingTeacher;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	USkeletalMesh* TeacherMesh = LoadObject<USkeletalMesh>(nullptr, CampusLoop2TeacherMeshPath);
	if (!TeacherMesh)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Name = FName(CampusLoop2TeacherActorName);
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASkeletalMeshActor* TeacherActor = World->SpawnActor<ASkeletalMeshActor>(ASkeletalMeshActor::StaticClass(), CampusLoop2TeacherLocation, CampusLoop2TeacherRotation, SpawnParameters);
	if (!TeacherActor)
	{
		return nullptr;
	}

	USkeletalMeshComponent* MeshComponent = TeacherActor->GetSkeletalMeshComponent();
	if (MeshComponent)
	{
		MeshComponent->SetMobility(EComponentMobility::Movable);
		MeshComponent->SetSkeletalMesh(TeacherMesh);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		MeshComponent->SetCollisionProfileName(TEXT("BlockAllDynamic"));

		if (UAnimSequence* LookAroundAnimation = LoadObject<UAnimSequence>(nullptr, CampusLoop2TeacherLookAroundAnimPath))
		{
			MeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			MeshComponent->PlayAnimation(LookAroundAnimation, true);
		}
	}

	PlaceActorVisualBottomAtFloor(TeacherActor, CampusLoop2TeacherLocation, CampusLoop2TeacherRotation, CampusLoop2TeacherScale, CampusLoop2PickupFloorZ);
	return TeacherActor;
}

USceneComponent* UCampusLoop1RuntimeSubsystem::EnsureLoop2TeacherVisionPivot()
{
	if (!LoopTeacherActor)
	{
		return nullptr;
	}

	const FName PivotName(TEXT("Loop2TeacherVisionPivot"));
	TArray<USceneComponent*> SceneComponents;
	LoopTeacherActor->GetComponents<USceneComponent>(SceneComponents);
	for (USceneComponent* SceneComponent : SceneComponents)
	{
		if (SceneComponent && SceneComponent->GetFName() == PivotName)
		{
			SceneComponent->SetRelativeLocation(FVector(0.0f, 0.0f, CampusLoop2TeacherEyeHeightOffset));
			SceneComponent->SetRelativeRotation(CampusLoop2TeacherVisionBaseRelativeRotation);
			return SceneComponent;
		}
	}

	USceneComponent* PivotComponent = NewObject<USceneComponent>(LoopTeacherActor, PivotName);
	PivotComponent->SetMobility(EComponentMobility::Movable);
	PivotComponent->SetupAttachment(LoopTeacherActor->GetRootComponent());
	PivotComponent->SetRelativeLocation(FVector(0.0f, 0.0f, CampusLoop2TeacherEyeHeightOffset));
	PivotComponent->SetRelativeRotation(CampusLoop2TeacherVisionBaseRelativeRotation);
	PivotComponent->RegisterComponent();
	LoopTeacherActor->AddInstanceComponent(PivotComponent);
	return PivotComponent;
}

AActor* UCampusLoop1RuntimeSubsystem::FindLoopTeacherActor() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		const FString ActorName = Actor->GetName();
		const FString ActorLabel = Actor->GetActorNameOrLabel();
		if (ActorName.Equals(CampusLoop2TeacherActorName, ESearchCase::IgnoreCase) || ActorLabel.Equals(CampusLoop2TeacherActorName, ESearchCase::IgnoreCase))
		{
			return Actor;
		}

		if ((ActorName.Contains(TEXT("Loop2")) && ActorName.Contains(TEXT("Teacher"))) || (ActorLabel.Contains(TEXT("Loop2")) && ActorLabel.Contains(TEXT("Teacher"))))
		{
			return Actor;
		}
	}

	return nullptr;
}

AActor* UCampusLoop1RuntimeSubsystem::FindLoop2PlacedKeyActor() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		if (Actor->GetName().Contains(CampusLoop2PlacedKeyLabel) || Actor->GetActorNameOrLabel().Contains(CampusLoop2PlacedKeyLabel))
		{
			return Actor;
		}
	}

	return nullptr;
}

bool UCampusLoop1RuntimeSubsystem::PlayerHasLoop2Item(FName ItemId) const
{
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	const UCampusInventoryComponent* Inventory = PlayerPawn ? PlayerPawn->FindComponentByClass<UCampusInventoryComponent>() : nullptr;
	return Inventory && Inventory->HasItem(ItemId);
}

void UCampusLoop1RuntimeSubsystem::RefreshLoop2PlacedKeyAvailability()
{
	if (!Loop2PlacedKeyInteractable)
	{
		return;
	}

	const bool bCabinetOpen = Loop2CabinetDoorComponent && Loop2CabinetDoorComponent->bIsOpen;
	Loop2PlacedKeyInteractable->bCanInteract = bCabinetOpen;
	Loop2PlacedKeyInteractable->InteractionText = bCabinetOpen
		? NSLOCTEXT("CampusHorror", "PlacedKeyPickupInteractionTextWhenCabinetOpen", "拾取钥匙")
		: FText::GetEmpty();
}

AActor* UCampusLoop1RuntimeSubsystem::FindLoop2PasswordNoteActor() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		if (Actor->GetName().Equals(CampusLoop2PasswordNoteActorName) || Actor->GetActorNameOrLabel().Equals(CampusLoop2PasswordNoteActorName))
		{
			return Actor;
		}
	}

	return nullptr;
}

AActor* UCampusLoop1RuntimeSubsystem::FindLoop2CabinetDoorActor() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		const FString ActorName = Actor->GetName();
		const FString ActorLabel = Actor->GetActorNameOrLabel();
		if (ActorName.Equals(CampusLoop2CabinetDoorLabel, ESearchCase::IgnoreCase) || ActorLabel.Equals(CampusLoop2CabinetDoorLabel, ESearchCase::IgnoreCase))
		{
			return Actor;
		}
	}

	return nullptr;
}

void UCampusLoop1RuntimeSubsystem::FindLoop2PlacedDoorActors(TArray<AActor*>& OutDoorActors) const
{
	OutDoorActors.Reset();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		const FString ActorName = Actor->GetName();
		const FString ActorLabel = Actor->GetActorNameOrLabel();
		FString MeshName;
		if (const UStaticMeshComponent* StaticMeshComponent = Actor->FindComponentByClass<UStaticMeshComponent>())
		{
			if (const UStaticMesh* StaticMesh = StaticMeshComponent->GetStaticMesh())
			{
				MeshName = StaticMesh->GetName();
			}
		}

		for (const TCHAR* DoorLabel : CampusLoop2DoorLabels)
		{
			if (ActorName.Contains(DoorLabel) || ActorLabel.Contains(DoorLabel) || MeshName.Contains(DoorLabel))
			{
				OutDoorActors.AddUnique(Actor);
				break;
			}
		}
	}
}

void UCampusLoop1RuntimeSubsystem::StartHallwayEscape()
{
	UWorld* World = GetWorld();
	APawn* PlayerPawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!World || !PlayerPawn)
	{
		return;
	}

	if (!bHasCachedPlayerStart)
	{
		CachePlayerStartFromWorld();
	}

	StopActiveChaser();

	const FVector SpawnLocation = PlayerPawn->GetActorLocation() - PlayerPawn->GetActorForwardVector() * 750.0f + FVector(0.0f, 0.0f, 20.0f);
	const FRotator SpawnRotation = (PlayerPawn->GetActorLocation() - SpawnLocation).Rotation();
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ActiveChaser = World->SpawnActor<ACampusChaserCharacter>(ACampusChaserCharacter::StaticClass(), SpawnLocation, SpawnRotation, SpawnParameters);
	if (ActiveChaser)
	{
		ActiveChaser->OnCaughtActor.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleChaserCaught);
		ActiveChaser->StartChasingPlayer();
	}
}

void UCampusLoop1RuntimeSubsystem::PlaceActorVisualBottomAtFloor(AActor* Actor, const FVector& TargetLocation, const FRotator& TargetRotation, const FVector& TargetScale, float FloorZ) const
{
	if (!Actor)
	{
		return;
	}

	Actor->SetActorScale3D(TargetScale);
	Actor->SetActorLocationAndRotation(TargetLocation, TargetRotation, false, nullptr, ETeleportType::TeleportPhysics);

	FBox Bounds(EForceInit::ForceInit);
	TArray<UPrimitiveComponent*> PrimitiveComponents;
	Actor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
	for (const UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (!PrimitiveComponent || !PrimitiveComponent->IsVisible())
		{
			continue;
		}

		Bounds += PrimitiveComponent->Bounds.GetBox();
	}

	if (!Bounds.IsValid)
	{
		return;
	}

	const float BottomOffset = FloorZ - Bounds.Min.Z;
	Actor->AddActorWorldOffset(FVector(0.0f, 0.0f, BottomOffset), false, nullptr, ETeleportType::TeleportPhysics);
}

void UCampusLoop1RuntimeSubsystem::HandleChaserCaught(AActor* CaughtActor)
{
	APawn* PlayerPawn = Cast<APawn>(CaughtActor);
	if (!PlayerPawn)
	{
		PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	}
	if (!PlayerPawn)
	{
		return;
	}

	StopActiveChaser();
	ResetPlayerToLoopStart();
	RestoreGameInput();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (UGameInstance* GameInstance = World->GetGameInstance())
	{
		if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance->GetSubsystem<UCampusLoopStateSubsystem>())
		{
			ApplyCurrentWorldState(LoopSubsystem->GetLoopState());
		}
	}
}

void UCampusLoop1RuntimeSubsystem::HandleTeacherTargetSpotted(AActor* TargetActor)
{
	if (!TargetActor || bTeacherResetQueued)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const float CurrentTime = World ? World->TimeSeconds : 0.0f;
	if (CurrentTime - TeacherVisionActivatedTime < CampusLoop2TeacherInitialGraceSeconds)
	{
		return;
	}

	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	if (!LoopSubsystem || !LoopSubsystem->IsInLoopState(ECampusLoopState::Loop2_StealthChase))
	{
		return;
	}

	bTeacherCurrentlySeesPlayer = true;
}

void UCampusLoop1RuntimeSubsystem::HandleTeacherTargetLost(AActor* TargetActor)
{
	if (!bTeacherResetQueued)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(TeacherResetTimerHandle);
		}
	}

	bTeacherCurrentlySeesPlayer = false;
}
