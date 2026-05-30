#include "CampusLoop1ExamManager.h"

#include "CampusLoop1ExamWidget.h"
#include "CampusLoopStateSubsystem.h"
#include "Components/LightComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
static FRotator CampusExamManagerLookAtYaw(const FVector& From, const FVector& To)
{
	const FVector FlatDirection(To.X - From.X, To.Y - From.Y, 0.0f);
	return FlatDirection.IsNearlyZero() ? FRotator::ZeroRotator : FlatDirection.Rotation();
}

static FRotator CampusExamManagerLookAtView(const FVector& From, const FVector& To)
{
	return (To - From).Rotation();
}
}

ACampusLoop1ExamManager::ACampusLoop1ExamManager()
	: StepCount(8)
	, TimeLimitSeconds(32.0f)
	, StartDelaySeconds(0.8f)
	, Loop1StartLocation(FVector(290.0f, 160.0f, 92.0f))
	, bApplyLoop2Lighting(true)
	, Loop2LightColor(FLinearColor(1.0f, 0.08f, 0.03f, 1.0f))
	, Loop2LightIntensityMultiplier(0.35f)
{
	PrimaryActorTick.bCanEverTick = false;
	SetActorHiddenInGame(true);
}

void ACampusLoop1ExamManager::BeginPlay()
{
	Super::BeginPlay();

	ResetPlayerToStart();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick([this]()
		{
			StartExam();
		});
	}
}

void ACampusLoop1ExamManager::StartExam()
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!PlayerController)
	{
		return;
	}

	ActiveWidget = CreateWidget<UCampusLoop1ExamWidget>(PlayerController, UCampusLoop1ExamWidget::StaticClass());
	if (!ActiveWidget)
	{
		return;
	}

	ActiveWidget->OnExamCompleted.AddDynamic(this, &ACampusLoop1ExamManager::HandleExamCompleted);
	ActiveWidget->OnExamFailed.AddDynamic(this, &ACampusLoop1ExamManager::HandleExamFailed);
	ActiveWidget->AddToViewport(50);
	ActiveWidget->StartExam(StepCount, TimeLimitSeconds);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ActiveWidget->TakeWidget());
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
}

void ACampusLoop1ExamManager::HandleExamCompleted()
{
	if (ActiveWidget)
	{
		ActiveWidget->RemoveFromParent();
		ActiveWidget = nullptr;
	}

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance->GetSubsystem<UCampusLoopStateSubsystem>())
		{
			LoopSubsystem->SetLoopState(ECampusLoopState::Loop2_StealthChase);
		}
	}

	ApplyLoop2State();

	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0))
	{
		PlayerController->SetInputMode(FInputModeGameOnly());
		PlayerController->bShowMouseCursor = false;
	}
}

void ACampusLoop1ExamManager::HandleExamFailed()
{
	if (ActiveWidget)
	{
		ActiveWidget->RemoveFromParent();
		ActiveWidget = nullptr;
	}

	ResetPlayerToStart();
	StartExam();
}

void ACampusLoop1ExamManager::ResetPlayerToStart()
{
	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn)
	{
		return;
	}

	const FVector DeskFocus = Loop1StartLocation + FVector(60.0f, 0.0f, 23.0f);
	const FRotator BodyRotation = CampusExamManagerLookAtYaw(Loop1StartLocation, DeskFocus);
	const FRotator ViewRotation = CampusExamManagerLookAtView(Loop1StartLocation + FVector(0.0f, 0.0f, 50.0f), DeskFocus);
	Pawn->SetActorLocation(Loop1StartLocation);
	Pawn->SetActorRotation(BodyRotation);
	if (AController* Controller = Pawn->GetController())
	{
		Controller->SetControlRotation(ViewRotation);
	}
}

void ACampusLoop1ExamManager::ApplyLoop2State()
{
}
