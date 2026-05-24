#include "CampusLoop1RuntimeSubsystem.h"

#include "CampusLoop1ExamWidget.h"
#include "CampusChaserCharacter.h"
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
const FRotator CampusLoop1StartRotation(0.0f, 180.0f, 0.0f);
const FLinearColor CampusLoop2LightColor(1.0f, 0.04f, 0.02f, 1.0f);
constexpr float CampusLoop2LightIntensityMultiplier = 0.28f;
const FLinearColor CampusLoop3LightColor(0.72f, 0.78f, 0.92f, 1.0f);
constexpr float CampusLoop3LightIntensityMultiplier = 0.92f;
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

	ResetPlayerToLoopStart();

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0);
	if (!PlayerController)
	{
		return;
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
		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance->GetSubsystem<UCampusLoopStateSubsystem>())
			{
				LoopSubsystem->SetLoopState(ECampusLoopState::Loop2_StealthChase);
			}
		}

		UGameplayStatics::OpenLevel(World, FName(TEXT("/Game/zoulang")));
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

	const FVector TargetLocation = bHasCachedPlayerStart ? CachedPlayerStartLocation : CampusLoop1StartLocation;
	const FRotator TargetRotation = bHasCachedPlayerStart ? CachedPlayerStartRotation : CampusLoop1StartRotation;
	Pawn->SetActorLocation(TargetLocation);
	Pawn->SetActorRotation(TargetRotation);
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
