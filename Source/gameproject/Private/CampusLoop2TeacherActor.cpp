#include "CampusLoop2TeacherActor.h"

#include "CampusLoopStateSubsystem.h"
#include "CampusVisionDetectorComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ACampusLoop2TeacherActor::ACampusLoop2TeacherActor()
	: bResetPlayerOnSpotted(true)
	, ResetDelaySeconds(0.6f)
	, ResetLocation(FVector(430.0f, 160.0f, 92.0f))
	, ResetRotation(FRotator(0.0f, 180.0f, 0.0f))
	, bResetQueued(false)
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	TeacherMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TeacherMesh"));
	TeacherMesh->SetupAttachment(SceneRoot);
	TeacherMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	VisionDetector = CreateDefaultSubobject<UCampusVisionDetectorComponent>(TEXT("VisionDetector"));
	VisionDetector->DetectionDistance = 1150.0f;
	VisionDetector->HorizontalAngleDegrees = 70.0f;
	VisionDetector->EyeHeightOffset = 165.0f;
	VisionDetector->DetectionInterval = 0.08f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		TeacherMesh->SetStaticMesh(CubeMesh.Object);
		TeacherMesh->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.9f));
		TeacherMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	}
}

void ACampusLoop2TeacherActor::BeginPlay()
{
	Super::BeginPlay();

	if (VisionDetector)
	{
		VisionDetector->OnTargetSpotted.AddDynamic(this, &ACampusLoop2TeacherActor::HandleTargetSpotted);
		VisionDetector->OnTargetLost.AddDynamic(this, &ACampusLoop2TeacherActor::HandleTargetLost);
	}
}

void ACampusLoop2TeacherActor::HandleTargetSpotted(AActor* TargetActor)
{
	if (!bResetPlayerOnSpotted || !TargetActor)
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	const UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	if (!LoopSubsystem || !LoopSubsystem->IsInLoopState(ECampusLoopState::Loop2_StealthChase))
	{
		return;
	}

	if (bResetQueued)
	{
		return;
	}

	bResetQueued = true;
	if (UWorld* World = GetWorld())
	{
		if (ResetDelaySeconds <= 0.0f)
		{
			ResetPlayerPawn();
		}
		else
		{
			World->GetTimerManager().SetTimer(ResetTimerHandle, this, &ACampusLoop2TeacherActor::ResetPlayerPawn, ResetDelaySeconds, false);
		}
	}
}

void ACampusLoop2TeacherActor::HandleTargetLost(AActor* TargetActor)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ResetTimerHandle);
	}

	bResetQueued = false;
}

void ACampusLoop2TeacherActor::ResetPlayerPawn()
{
	bResetQueued = false;

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		return;
	}

	PlayerPawn->SetActorLocation(ResetLocation);
	PlayerPawn->SetActorRotation(ResetRotation);
	if (AController* Controller = PlayerPawn->GetController())
	{
		Controller->SetControlRotation(ResetRotation);
	}
}
