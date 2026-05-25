#include "CampusVisionDetectorComponent.h"

#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

UCampusVisionDetectorComponent::UCampusVisionDetectorComponent()
	: DetectionDistance(900.0f)
	, HorizontalAngleDegrees(65.0f)
	, EyeHeightOffset(160.0f)
	, DetectionInterval(0.1f)
	, bRequireLineOfSight(true)
	, TraceChannel(ECC_Visibility)
	, bAutoStart(true)
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCampusVisionDetectorComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoStart)
	{
		StartDetection();
	}
}

void UCampusVisionDetectorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopDetection();
	Super::EndPlay(EndPlayReason);
}

void UCampusVisionDetectorComponent::StartDetection()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(DetectionTimerHandle, this, &UCampusVisionDetectorComponent::EvaluatePlayerPawn, DetectionInterval, true);
	}
}

void UCampusVisionDetectorComponent::StopDetection()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DetectionTimerHandle);
	}
}

bool UCampusVisionDetectorComponent::IsTargetVisible(AActor* TargetActor) const
{
	const AActor* Owner = GetOwner();
	const UWorld* World = GetWorld();
	if (!Owner || !TargetActor || TargetActor == Owner || !World)
	{
		return false;
	}

	const FVector EyeLocation = GetEyeLocation();
	FVector TargetLocation = TargetActor->GetActorLocation();
	if (const APawn* TargetPawn = Cast<APawn>(TargetActor))
	{
		FRotator ViewRotation;
		TargetPawn->GetActorEyesViewPoint(TargetLocation, ViewRotation);
	}
	const FVector ToTarget = TargetLocation - EyeLocation;
	const float DistanceSquared = ToTarget.SizeSquared();
	if (DistanceSquared > FMath::Square(DetectionDistance))
	{
		return false;
	}

	const FVector Forward = Owner->GetActorForwardVector().GetSafeNormal2D();
	const FVector DirectionToTarget = ToTarget.GetSafeNormal2D();
	const float HalfAngleRadians = FMath::DegreesToRadians(HorizontalAngleDegrees * 0.5f);
	const float MinimumDot = FMath::Cos(HalfAngleRadians);
	if (FVector::DotProduct(Forward, DirectionToTarget) < MinimumDot)
	{
		return false;
	}

	if (!bRequireLineOfSight)
	{
		return true;
	}

	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CampusVisionDetector), false, Owner);
	const bool bHit = World->LineTraceSingleByChannel(Hit, EyeLocation, TargetLocation, TraceChannel, QueryParams);
	return !bHit || Hit.GetActor() == TargetActor;
}

void UCampusVisionDetectorComponent::EvaluatePlayerPawn()
{
	AActor* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	AActor* NewVisibleTarget = IsTargetVisible(PlayerPawn) ? PlayerPawn : nullptr;

	if (VisibleTarget == NewVisibleTarget)
	{
		return;
	}

	AActor* OldVisibleTarget = VisibleTarget;
	VisibleTarget = NewVisibleTarget;

	if (VisibleTarget)
	{
		OnTargetSpotted.Broadcast(VisibleTarget);
	}
	else if (OldVisibleTarget)
	{
		OnTargetLost.Broadcast(OldVisibleTarget);
	}
}

FVector UCampusVisionDetectorComponent::GetEyeLocation() const
{
	const AActor* Owner = GetOwner();
	return Owner ? Owner->GetActorLocation() + FVector(0.0f, 0.0f, EyeHeightOffset) : FVector::ZeroVector;
}
