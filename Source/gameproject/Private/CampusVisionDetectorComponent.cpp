#include "CampusVisionDetectorComponent.h"

#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

UCampusVisionDetectorComponent::UCampusVisionDetectorComponent()
	: DetectionDistance(900.0f)
	, HorizontalAngleDegrees(65.0f)
	, VerticalAngleDegrees(48.0f)
	, EyeHeightOffset(160.0f)
	, DetectionInterval(0.1f)
	, bRequireLineOfSight(true)
	, TraceChannel(ECC_Visibility)
	, bUseTargetEyePointOnly(false)
	, VisionOriginComponent(nullptr)
	, CrouchedEyePointLowerAmount(18.0f)
	, CrouchedBodySampleHeightAlpha(0.22f)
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
	TArray<FVector> SamplePoints;
	BuildTargetSamplePoints(TargetActor, SamplePoints);
	for (const FVector& SamplePoint : SamplePoints)
	{
		if (!IsPointInsideVisionCone(EyeLocation, SamplePoint))
		{
			continue;
		}
		if (!bRequireLineOfSight || HasLineOfSightToPoint(EyeLocation, SamplePoint, TargetActor))
		{
			return true;
		}
	}

	return false;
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
	if (VisionOriginComponent)
	{
		return VisionOriginComponent->GetComponentLocation();
	}

	const AActor* Owner = GetOwner();
	return Owner ? Owner->GetActorLocation() + FVector(0.0f, 0.0f, EyeHeightOffset) : FVector::ZeroVector;
}

FVector UCampusVisionDetectorComponent::GetVisionForwardVector() const
{
	if (VisionOriginComponent)
	{
		return VisionOriginComponent->GetForwardVector().GetSafeNormal();
	}

	const AActor* Owner = GetOwner();
	return Owner ? Owner->GetActorForwardVector().GetSafeNormal() : FVector::ZeroVector;
}

bool UCampusVisionDetectorComponent::IsPointInsideVisionCone(const FVector& EyeLocation, const FVector& TargetLocation) const
{
	if (!GetOwner())
	{
		return false;
	}

	const FVector ToTarget = TargetLocation - EyeLocation;
	if (ToTarget.SizeSquared() > FMath::Square(DetectionDistance))
	{
		return false;
	}

	const FVector Forward = GetVisionForwardVector();
	const FVector DirectionToTarget = ToTarget.GetSafeNormal();
	if (Forward.IsNearlyZero() || DirectionToTarget.IsNearlyZero())
	{
		return false;
	}

	const FVector FlatForward = FVector(Forward.X, Forward.Y, 0.0f).GetSafeNormal();
	const FVector FlatDirectionToTarget = FVector(DirectionToTarget.X, DirectionToTarget.Y, 0.0f).GetSafeNormal();
	if (FlatForward.IsNearlyZero() || FlatDirectionToTarget.IsNearlyZero())
	{
		return false;
	}

	const float HalfHorizontalAngleRadians = FMath::DegreesToRadians(HorizontalAngleDegrees * 0.5f);
	if (FVector::DotProduct(FlatForward, FlatDirectionToTarget) < FMath::Cos(HalfHorizontalAngleRadians))
	{
		return false;
	}

	const float VerticalAngleRadians = FMath::Abs(FMath::Atan2(ToTarget.Z, FVector(ToTarget.X, ToTarget.Y, 0.0f).Size()));
	const float HalfVerticalAngleRadians = FMath::DegreesToRadians(VerticalAngleDegrees * 0.5f);
	return VerticalAngleRadians <= HalfVerticalAngleRadians;
}

bool UCampusVisionDetectorComponent::HasLineOfSightToPoint(const FVector& EyeLocation, const FVector& TargetLocation, const AActor* TargetActor) const
{
	const AActor* Owner = GetOwner();
	const UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return false;
	}

	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CampusVisionDetector), false, Owner);
	QueryParams.AddIgnoredActor(Owner);
	const bool bHit = World->LineTraceSingleByChannel(Hit, EyeLocation, TargetLocation, TraceChannel, QueryParams);
	if (!bHit)
	{
		return true;
	}

	AActor* HitActor = Hit.GetActor();
	return HitActor == TargetActor || (HitActor && TargetActor && HitActor->IsAttachedTo(TargetActor));
}

void UCampusVisionDetectorComponent::BuildTargetSamplePoints(AActor* TargetActor, TArray<FVector>& OutSamplePoints) const
{
	OutSamplePoints.Reset();
	if (!TargetActor)
	{
		return;
	}

	FVector EyePoint = TargetActor->GetActorLocation();
	if (const APawn* TargetPawn = Cast<APawn>(TargetActor))
	{
		FRotator ViewRotation;
		TargetPawn->GetActorEyesViewPoint(EyePoint, ViewRotation);
		if (const ACharacter* TargetCharacter = Cast<ACharacter>(TargetPawn); TargetCharacter && TargetCharacter->bIsCrouched)
		{
			EyePoint.Z -= CrouchedEyePointLowerAmount;
		}
	}
	OutSamplePoints.Add(EyePoint);

	if (bUseTargetEyePointOnly)
	{
		return;
	}

	if (const APawn* TargetPawn = Cast<APawn>(TargetActor))
	{
		if (const UCapsuleComponent* Capsule = TargetPawn->FindComponentByClass<UCapsuleComponent>())
		{
			const FVector ActorLocation = TargetPawn->GetActorLocation();
			const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
			const ACharacter* TargetCharacter = Cast<ACharacter>(TargetPawn);
			const float HeightAlpha = TargetCharacter && TargetCharacter->bIsCrouched ? CrouchedBodySampleHeightAlpha : 0.35f;
			OutSamplePoints.Add(ActorLocation + FVector(0.0f, 0.0f, FMath::Clamp(HalfHeight * HeightAlpha, 18.0f, 65.0f)));
			return;
		}
	}

	OutSamplePoints.Add(TargetActor->GetActorLocation());
}
