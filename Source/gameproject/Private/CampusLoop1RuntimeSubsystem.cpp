#include "CampusLoop1RuntimeSubsystem.h"

#include "CampusLoop1ExamWidget.h"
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
			LoopSubsystem->ResetToFirstLoop();
		}
	}

	ResetPlayerToLoopStart();
	InWorld.GetTimerManager().SetTimerForNextTick(this, &UCampusLoop1RuntimeSubsystem::StartExam);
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
	}

	ApplyLoop2State();
	RestoreGameInput();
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

bool UCampusLoop1RuntimeSubsystem::ShouldRunInWorld(const UWorld& InWorld) const
{
	if (InWorld.WorldType != EWorldType::PIE && InWorld.WorldType != EWorldType::Game)
	{
		return false;
	}

	const FString MapName = InWorld.GetMapName();
	return MapName.Contains(TEXT("inclassroom"));
}

void UCampusLoop1RuntimeSubsystem::ResetPlayerToLoopStart() const
{
	UWorld* World = GetWorld();
	APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!Pawn)
	{
		return;
	}

	Pawn->SetActorLocation(CampusLoop1StartLocation);
	Pawn->SetActorRotation(CampusLoop1StartRotation);
	if (AController* Controller = Pawn->GetController())
	{
		Controller->SetControlRotation(CampusLoop1StartRotation);
	}
}

void UCampusLoop1RuntimeSubsystem::ApplyLoop2State() const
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

			LightComponent->SetMobility(EComponentMobility::Movable);
			LightComponent->SetLightColor(CampusLoop2LightColor);
			LightComponent->SetIntensity(LightComponent->Intensity * CampusLoop2LightIntensityMultiplier);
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
