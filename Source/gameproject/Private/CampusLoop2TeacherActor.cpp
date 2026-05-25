#include "CampusLoop2TeacherActor.h"

#include "CampusLoopStateSubsystem.h"
#include "CampusVisionDetectorComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ACampusLoop2TeacherActor::ACampusLoop2TeacherActor()
	: bResetPlayerOnSpotted(true)
	, ResetDelaySeconds(0.6f)
	, ResetLocation(FVector(430.0f, 160.0f, 92.0f))
	, ResetRotation(FRotator(0.0f, 0.0f, 0.0f))
	, SweepYawDegrees(42.0f)
	, SweepSpeedDegreesPerSecond(24.0f)
	, InitialGraceSeconds(1.5f)
	, CurrentSweepYaw(0.0f)
	, SweepDirection(1.0f)
	, SpawnedWorldTime(0.0f)
	, bResetQueued(false)
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	TeacherMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TeacherMesh"));
	TeacherMesh->SetupAttachment(SceneRoot);
	TeacherMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	VisionBeam = CreateDefaultSubobject<USpotLightComponent>(TEXT("VisionBeam"));
	VisionBeam->SetupAttachment(SceneRoot);
	VisionBeam->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
	VisionBeam->SetRelativeRotation(FRotator(-7.5f, 0.0f, 0.0f));
	VisionBeam->SetLightColor(FLinearColor(1.0f, 0.0f, 0.0f));
	VisionBeam->SetIntensity(18000.0f);
	VisionBeam->SetAttenuationRadius(1150.0f);
	VisionBeam->SetInnerConeAngle(16.0f);
	VisionBeam->SetOuterConeAngle(34.0f);
	VisionBeam->SetVolumetricScatteringIntensity(5.5f);
	VisionBeam->SetCastShadows(true);

	VisionDetector = CreateDefaultSubobject<UCampusVisionDetectorComponent>(TEXT("VisionDetector"));
	VisionDetector->DetectionDistance = 1150.0f;
	VisionDetector->HorizontalAngleDegrees = 70.0f;
	VisionDetector->EyeHeightOffset = 165.0f;
	VisionDetector->DetectionInterval = 0.08f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		TeacherMesh->SetStaticMesh(CubeMesh.Object);
		TeacherMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 1.75f));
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

	BaseRotation = GetActorRotation();
	SpawnedWorldTime = GetWorld() ? GetWorld()->TimeSeconds : 0.0f;
	ConfigureVisionCone();
}

void ACampusLoop2TeacherActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const bool bLoop2Active = IsLoop2Active();
	SetActorHiddenInGame(!bLoop2Active);
	SetActorEnableCollision(bLoop2Active);
	if (VisionBeam)
	{
		VisionBeam->SetVisibility(bLoop2Active, true);
	}
	if (!bLoop2Active)
	{
		return;
	}
	UpdateSweep(DeltaTime);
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

	if (GetWorld() && GetWorld()->TimeSeconds - SpawnedWorldTime < InitialGraceSeconds)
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

void ACampusLoop2TeacherActor::UpdateSweep(float DeltaTime)
{
	if (SweepYawDegrees <= 0.0f || SweepSpeedDegreesPerSecond <= 0.0f)
	{
		return;
	}

	CurrentSweepYaw += SweepDirection * SweepSpeedDegreesPerSecond * DeltaTime;
	if (CurrentSweepYaw > SweepYawDegrees)
	{
		CurrentSweepYaw = SweepYawDegrees;
		SweepDirection = -1.0f;
	}
	else if (CurrentSweepYaw < -SweepYawDegrees)
	{
		CurrentSweepYaw = -SweepYawDegrees;
		SweepDirection = 1.0f;
	}

	SetActorRotation(BaseRotation + FRotator(0.0f, CurrentSweepYaw, 0.0f));
}

void ACampusLoop2TeacherActor::ConfigureVisionCone()
{
	if (!VisionBeam || !VisionDetector)
	{
		return;
	}

	VisionBeam->SetAttenuationRadius(VisionDetector->DetectionDistance);
	VisionBeam->SetInnerConeAngle(FMath::Max(8.0f, VisionDetector->HorizontalAngleDegrees * 0.22f));
	VisionBeam->SetOuterConeAngle(VisionDetector->HorizontalAngleDegrees * 0.5f);
}

bool ACampusLoop2TeacherActor::IsLoop2Active() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	return LoopSubsystem && LoopSubsystem->IsInLoopState(ECampusLoopState::Loop2_StealthChase);
}
