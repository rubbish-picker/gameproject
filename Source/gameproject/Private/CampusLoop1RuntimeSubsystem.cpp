#include "CampusLoop1RuntimeSubsystem.h"

#include "CampusLoop1ExamWidget.h"
#include "CampusChaserCharacter.h"
#include "CampusHorrorPlayerCharacter.h"
#include "CampusLoop2DoorActor.h"
#include "CampusLoop2KeyPickupActor.h"
#include "CampusLoop2TeacherActor.h"
#include "CampusLoopStateSubsystem.h"
#include "Components/LightComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
constexpr int32 CampusLoop1StepCount = 12;
constexpr float CampusLoop1TimeLimitSeconds = 18.0f;
const FVector CampusLoop1StartLocation(430.0f, 160.0f, 92.0f);
const FVector CampusTeachingBlackboardFocus(930.0f, 80.0f, 300.0f);
const FVector CampusLoop1SeatedLocation(430.0f, 160.0f, 92.0f);
const FVector CampusLoop1AfterExamLocation(430.0f, 160.0f, 92.0f);
const FVector CampusLoop2KeyLocation(890.0f, 560.0f, 150.0f);
const FRotator CampusLoop2KeyRotation(0.0f, 35.0f, 0.0f);
const FVector CampusLoop2DoorLocation(920.0f, 590.0f, 110.0f);
const FRotator CampusLoop2DoorRotation(0.0f, 90.0f, 0.0f);
const FLinearColor CampusLoop2LightColor(1.0f, 0.04f, 0.02f, 1.0f);
constexpr float CampusLoop2LightIntensityMultiplier = 0.28f;
const FLinearColor CampusLoop3LightColor(0.72f, 0.78f, 0.92f, 1.0f);
constexpr float CampusLoop3LightIntensityMultiplier = 0.92f;

FRotator CampusLookAtYaw(const FVector& From, const FVector& To)
{
	const FVector FlatDirection(To.X - From.X, To.Y - From.Y, 0.0f);
	return FlatDirection.IsNearlyZero() ? FRotator::ZeroRotator : FlatDirection.Rotation();
}

FRotator CampusLookAtView(const FVector& From, const FVector& To)
{
	return (To - From).Rotation();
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
		const FRotator BodyRotation = CampusLookAtYaw(CampusLoop1SeatedLocation, CampusTeachingBlackboardFocus);
		const FRotator ViewRotation = CampusLookAtView(CampusLoop1SeatedLocation + FVector(0.0f, 0.0f, 50.0f), CampusTeachingBlackboardFocus);
		Pawn->SetActorEnableCollision(false);
		Pawn->SetActorLocation(CampusLoop1SeatedLocation);
		Pawn->SetActorRotation(BodyRotation);
		if (ACampusHorrorPlayerCharacter* CampusCharacter = Cast<ACampusHorrorPlayerCharacter>(Pawn))
		{
			CampusCharacter->SetExamSeatedCamera(true);
		}
		if (AController* Controller = Pawn->GetController())
		{
			Controller->SetControlRotation(ViewRotation);
		}
		UE_LOG(LogTemp, Log, TEXT("Campus Loop1 seated player at %s body=%s view=%s board=%s."),
			*CampusLoop1SeatedLocation.ToString(), *BodyRotation.ToString(), *ViewRotation.ToString(), *CampusTeachingBlackboardFocus.ToString());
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
			const FRotator BodyRotation = CampusLookAtYaw(CampusLoop1AfterExamLocation, CampusTeachingBlackboardFocus);
			Pawn->SetActorEnableCollision(true);
			Pawn->SetActorLocation(CampusLoop1AfterExamLocation, false, nullptr, ETeleportType::TeleportPhysics);
			Pawn->SetActorRotation(BodyRotation);
			if (AController* Controller = Pawn->GetController())
			{
				Controller->SetControlRotation(BodyRotation);
			}
			UE_LOG(LogTemp, Log, TEXT("Campus Loop1 exam completed player release at %s rotation=%s."),
				*CampusLoop1AfterExamLocation.ToString(), *BodyRotation.ToString());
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
		switch (LoopState)
		{
		case ECampusLoopState::Loop1_Normal:
			StopActiveChaser();
			RestoreBaseLighting();
			ResetPlayerToLoopStart();
			World->GetTimerManager().SetTimerForNextTick(this, &UCampusLoop1RuntimeSubsystem::StartExam);
			break;
		case ECampusLoopState::Loop2_StealthChase:
			StopActiveChaser();
			EnsureLoop2Actors();
			ApplyLightingPreset(CampusLoop2LightColor, CampusLoop2LightIntensityMultiplier);
			RestoreGameInput();
			break;
		case ECampusLoopState::Loop3_DreamBreak:
			StopActiveChaser();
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
			RestoreBaseLighting();
			RestoreGameInput();
			break;
		case ECampusLoopState::Loop2_StealthChase:
			ApplyLightingPreset(CampusLoop2LightColor, CampusLoop2LightIntensityMultiplier);
			StartHallwayEscape();
			RestoreGameInput();
			break;
		case ECampusLoopState::Loop3_DreamBreak:
			StopActiveChaser();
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

	const FVector TargetLocation = CampusLoop1StartLocation;
	const FRotator TargetRotation = CampusLookAtYaw(CampusLoop1StartLocation, CampusTeachingBlackboardFocus);
	Pawn->SetActorEnableCollision(true);
	Pawn->SetActorLocation(TargetLocation);
	Pawn->SetActorRotation(TargetRotation);
	if (ACampusHorrorPlayerCharacter* CampusCharacter = Cast<ACampusHorrorPlayerCharacter>(Pawn))
	{
		CampusCharacter->SetExamSeatedCamera(false);
	}
	if (AController* Controller = Pawn->GetController())
	{
		Controller->SetControlRotation(TargetRotation);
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
			LightComponent->SetLightColor(LightColor);
			LightComponent->SetIntensity(CachedState->Intensity * IntensityMultiplier);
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
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (RuntimeTeacher)
	{
		RuntimeTeacher->Destroy();
		RuntimeTeacher = nullptr;
	}

	if (!IsValid(RuntimeKey))
	{
		RuntimeKey = World->SpawnActor<ACampusLoop2KeyPickupActor>(ACampusLoop2KeyPickupActor::StaticClass(), CampusLoop2KeyLocation, CampusLoop2KeyRotation, SpawnParameters);
	}
	if (RuntimeKey)
	{
		RuntimeKey->SetActorLocation(CampusLoop2KeyLocation);
		RuntimeKey->SetActorRotation(CampusLoop2KeyRotation);
	}

	if (!IsValid(RuntimeDoor))
	{
		RuntimeDoor = World->SpawnActor<ACampusLoop2DoorActor>(ACampusLoop2DoorActor::StaticClass(), CampusLoop2DoorLocation, CampusLoop2DoorRotation, SpawnParameters);
	}
	if (RuntimeDoor)
	{
		RuntimeDoor->SetActorLocation(CampusLoop2DoorLocation);
		RuntimeDoor->SetActorRotation(CampusLoop2DoorRotation);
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
