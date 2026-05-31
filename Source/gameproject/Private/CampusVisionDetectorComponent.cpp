#include "CampusVisionDetectorComponent.h"

#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
float CampusVisionHorizontalAngleBetween(const FVector& A, const FVector& B)
{
	const FVector FlatA(A.X, A.Y, 0.0f);
	const FVector FlatB(B.X, B.Y, 0.0f);
	if (FlatA.IsNearlyZero() || FlatB.IsNearlyZero())
	{
		return 999.0f;
	}

	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(FlatA.GetSafeNormal(), FlatB.GetSafeNormal()), -1.0f, 1.0f)));
}

const USpotLightComponent* CampusFindTeacherVisionBeam(const AActor* Owner)
{
	if (!Owner)
	{
		return nullptr;
	}

	TArray<USpotLightComponent*> SpotLights;
	Owner->GetComponents<USpotLightComponent>(SpotLights);
	for (const USpotLightComponent* SpotLight : SpotLights)
	{
		if (SpotLight && SpotLight->GetFName() == FName(TEXT("Loop2TeacherVisionBeam")))
		{
			return SpotLight;
		}
	}

	return nullptr;
}

FVector CampusTeacherVisionBeamVisualForward(const USpotLightComponent* BeamComponent)
{
	return BeamComponent ? BeamComponent->GetForwardVector().GetSafeNormal() : FVector::ZeroVector;
}

bool CampusVisionShouldIgnoreSmallOccluder(const FHitResult& Hit)
{
	const UPrimitiveComponent* HitComponent = Hit.GetComponent();
	if (!HitComponent)
	{
		return false;
	}

	const FVector Extent = HitComponent->Bounds.BoxExtent;
	const float MaxHorizontalExtent = FMath::Max(Extent.X, Extent.Y);
	const float Height = Extent.Z * 2.0f;
	const float Radius = HitComponent->Bounds.SphereRadius;
	return Radius <= 70.0f && MaxHorizontalExtent <= 55.0f && Height <= 95.0f;
}

bool CampusVisionHitReachesTarget(const FHitResult& Hit, const AActor* TargetActor)
{
	const AActor* HitActor = Hit.GetActor();
	return !HitActor || HitActor == TargetActor || (HitActor && TargetActor && HitActor->IsAttachedTo(TargetActor));
}
}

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
	, bDebugVision(false)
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
		World->GetTimerManager().ClearTimer(DetectionTimerHandle);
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
	FString DebugReason;
	for (const FVector& SamplePoint : SamplePoints)
	{
		if (bDebugVision)
		{
			FString SampleReason;
			DescribePointVisibility(EyeLocation, SamplePoint, TargetActor, SampleReason);
			DebugReason += SampleReason;
		}

		if (!IsPointInsideVisionCone(EyeLocation, SamplePoint))
		{
			continue;
		}
		if (!bRequireLineOfSight || HasLineOfSightToPoint(EyeLocation, SamplePoint, TargetActor))
		{
			if (bDebugVision)
			{
				const USpotLightComponent* VisionBeam = CampusFindTeacherVisionBeam(Owner);
				const FVector BeamVisualForward = CampusTeacherVisionBeamVisualForward(VisionBeam);
				const float VisualForwardDelta = VisionBeam ? CampusVisionHorizontalAngleBetween(GetVisionForwardVector(), BeamVisualForward) : 999.0f;
				const bool bVisualConeMismatch = !VisionBeam || VisualForwardDelta > 3.0f || FMath::Abs(VisionBeam->OuterConeAngle * 2.0f - HorizontalAngleDegrees) > 3.0f || FMath::Abs(VisionBeam->AttenuationRadius - DetectionDistance) > 1.0f;
				UE_LOG(LogTemp, Warning, TEXT("Campus Vision visible visualConeMismatch=%d owner=%s target=%s eye=%s forward=%s origin=%s beam=%s beamForward=%s visualForwardDelta=%.1f detectorH=%.1f detectorV=%.1f detectorDist=%.1f beamOuter=%.1f beamRadius=%.1f samples=%d %s"),
					bVisualConeMismatch,
					*Owner->GetName(),
					*TargetActor->GetName(),
					*EyeLocation.ToString(),
					*GetVisionForwardVector().ToString(),
					VisionOriginComponent ? *VisionOriginComponent->GetName() : TEXT("OwnerEyeOffset"),
					VisionBeam ? *VisionBeam->GetName() : TEXT("None"),
					VisionBeam ? *BeamVisualForward.ToString() : TEXT("None"),
					VisualForwardDelta,
					HorizontalAngleDegrees,
					VerticalAngleDegrees,
					DetectionDistance,
					VisionBeam ? VisionBeam->OuterConeAngle : -1.0f,
					VisionBeam ? VisionBeam->AttenuationRadius : -1.0f,
					SamplePoints.Num(),
					*DebugReason);
			}
			return true;
		}
	}

	if (bDebugVision)
	{
		const USpotLightComponent* VisionBeam = CampusFindTeacherVisionBeam(Owner);
		const FVector BeamVisualForward = CampusTeacherVisionBeamVisualForward(VisionBeam);
		const float VisualForwardDelta = VisionBeam ? CampusVisionHorizontalAngleBetween(GetVisionForwardVector(), BeamVisualForward) : 999.0f;
		const bool bVisualConeMismatch = !VisionBeam || VisualForwardDelta > 3.0f || FMath::Abs(VisionBeam->OuterConeAngle * 2.0f - HorizontalAngleDegrees) > 3.0f || FMath::Abs(VisionBeam->AttenuationRadius - DetectionDistance) > 1.0f;
		UE_LOG(LogTemp, Warning, TEXT("Campus Vision blocked visualConeMismatch=%d owner=%s target=%s eye=%s forward=%s origin=%s beam=%s beamForward=%s visualForwardDelta=%.1f detectorH=%.1f detectorV=%.1f detectorDist=%.1f beamOuter=%.1f beamRadius=%.1f samples=%d %s"),
			bVisualConeMismatch,
			*Owner->GetName(),
			*TargetActor->GetName(),
			*EyeLocation.ToString(),
			*GetVisionForwardVector().ToString(),
			VisionOriginComponent ? *VisionOriginComponent->GetName() : TEXT("OwnerEyeOffset"),
			VisionBeam ? *VisionBeam->GetName() : TEXT("None"),
			VisionBeam ? *BeamVisualForward.ToString() : TEXT("None"),
			VisualForwardDelta,
			HorizontalAngleDegrees,
			VerticalAngleDegrees,
			DetectionDistance,
			VisionBeam ? VisionBeam->OuterConeAngle : -1.0f,
			VisionBeam ? VisionBeam->AttenuationRadius : -1.0f,
			SamplePoints.Num(),
			*DebugReason);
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
	const FVector Forward = GetVisionForwardVector();
	const USceneComponent* OriginComponent = VisionOriginComponent.Get();
	const FVector Right = OriginComponent ? OriginComponent->GetRightVector().GetSafeNormal() : GetOwner()->GetActorRightVector().GetSafeNormal();
	const FVector Up = OriginComponent ? OriginComponent->GetUpVector().GetSafeNormal() : GetOwner()->GetActorUpVector().GetSafeNormal();
	const FVector DirectionToTarget = ToTarget.GetSafeNormal();
	if (Forward.IsNearlyZero() || Right.IsNearlyZero() || Up.IsNearlyZero() || DirectionToTarget.IsNearlyZero())
	{
		return false;
	}

	const float AxialDistance = FVector::DotProduct(ToTarget, Forward);
	if (AxialDistance <= KINDA_SMALL_NUMBER || AxialDistance > DetectionDistance)
	{
		return false;
	}

	const float ForwardDirectionDot = FVector::DotProduct(DirectionToTarget, Forward);
	if (ForwardDirectionDot <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const float HorizontalAngleRadians = FMath::Abs(FMath::Atan2(FVector::DotProduct(DirectionToTarget, Right), ForwardDirectionDot));
	const float VerticalAngleRadians = FMath::Abs(FMath::Atan2(FVector::DotProduct(DirectionToTarget, Up), ForwardDirectionDot));
	const float HalfHorizontalAngleRadians = FMath::DegreesToRadians(HorizontalAngleDegrees * 0.5f);
	const float HalfVerticalAngleRadians = FMath::DegreesToRadians(VerticalAngleDegrees * 0.5f);
	if (HorizontalAngleRadians > HalfHorizontalAngleRadians)
	{
		return false;
	}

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

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CampusVisionDetector), false, Owner);
	QueryParams.AddIgnoredActor(Owner);

	TArray<FHitResult> Hits;
	const bool bHit = World->LineTraceMultiByChannel(Hits, EyeLocation, TargetLocation, TraceChannel, QueryParams);
	if (!bHit || Hits.Num() == 0)
	{
		return true;
	}

	for (const FHitResult& Hit : Hits)
	{
		if (CampusVisionHitReachesTarget(Hit, TargetActor))
		{
			return true;
		}

		if (CampusVisionShouldIgnoreSmallOccluder(Hit))
		{
			continue;
		}

		return false;
	}

	return true;
}

void UCampusVisionDetectorComponent::DescribePointVisibility(const FVector& EyeLocation, const FVector& TargetLocation, const AActor* TargetActor, FString& OutReason) const
{
	const AActor* Owner = GetOwner();
	const UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		OutReason += TEXT("[no owner/world] ");
		return;
	}

	const FVector ToTarget = TargetLocation - EyeLocation;
	const FVector Forward = GetVisionForwardVector();
	const FVector DirectionToTarget = ToTarget.GetSafeNormal();
	const FVector FlatForward = FVector(Forward.X, Forward.Y, 0.0f).GetSafeNormal();
	const FVector FlatDirectionToTarget = FVector(DirectionToTarget.X, DirectionToTarget.Y, 0.0f).GetSafeNormal();
	const float Distance = ToTarget.Size();
	const float HorizontalAngle = (!FlatForward.IsNearlyZero() && !FlatDirectionToTarget.IsNearlyZero())
		? FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(FlatForward, FlatDirectionToTarget), -1.0f, 1.0f)))
		: 999.0f;
	const float VerticalAngle = FMath::Abs(FMath::RadiansToDegrees(FMath::Atan2(ToTarget.Z, FVector(ToTarget.X, ToTarget.Y, 0.0f).Size())));
	const bool bInside = IsPointInsideVisionCone(EyeLocation, TargetLocation);
	const USpotLightComponent* VisionBeam = CampusFindTeacherVisionBeam(Owner);
	const FVector BeamVisualForward = CampusTeacherVisionBeamVisualForward(VisionBeam);
	const float VisualForwardDelta = VisionBeam ? CampusVisionHorizontalAngleBetween(Forward, BeamVisualForward) : 999.0f;
	const bool bVisualConeMismatch = !VisionBeam || VisualForwardDelta > 3.0f || FMath::Abs(VisionBeam->OuterConeAngle * 2.0f - HorizontalAngleDegrees) > 3.0f || FMath::Abs(VisionBeam->AttenuationRadius - DetectionDistance) > 1.0f;

	FString LineOfSightText = TEXT("los=off");
	if (bRequireLineOfSight)
	{
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CampusVisionDetectorDebug), false, Owner);
		QueryParams.AddIgnoredActor(Owner);
		TArray<FHitResult> Hits;
		const bool bHit = World->LineTraceMultiByChannel(Hits, EyeLocation, TargetLocation, TraceChannel, QueryParams);
		const FHitResult* BlockingHit = nullptr;
		for (const FHitResult& Hit : Hits)
		{
			if (CampusVisionHitReachesTarget(Hit, TargetActor))
			{
				break;
			}

			if (CampusVisionShouldIgnoreSmallOccluder(Hit))
			{
				continue;
			}

			BlockingHit = &Hit;
			break;
		}
		const AActor* HitActor = BlockingHit ? BlockingHit->GetActor() : nullptr;
		const bool bClear = !bHit || !BlockingHit;
		LineOfSightText = FString::Printf(TEXT("los=%s hit=%s hitPoint=%s"),
			bClear ? TEXT("clear") : TEXT("blocked"),
			HitActor ? *HitActor->GetActorNameOrLabel() : TEXT("None"),
			BlockingHit ? *BlockingHit->ImpactPoint.ToString() : TEXT("None"));
	}

	OutReason += FString::Printf(TEXT("[point=%s dist=%.1f/%.1f h=%.1f/%.1f v=%.1f/%.1f inside=%d visualConeMismatch=%d visualForwardDelta=%.1f beamOuter=%.1f beamRadius=%.1f %s] "),
		*TargetLocation.ToString(),
		Distance,
		DetectionDistance,
		HorizontalAngle,
		HorizontalAngleDegrees * 0.5f,
		VerticalAngle,
		VerticalAngleDegrees * 0.5f,
		bInside,
		bVisualConeMismatch,
		VisualForwardDelta,
		VisionBeam ? VisionBeam->OuterConeAngle : -1.0f,
		VisionBeam ? VisionBeam->AttenuationRadius : -1.0f,
		*LineOfSightText);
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
			const float Radius = Capsule->GetScaledCapsuleRadius();
			const ACharacter* TargetCharacter = Cast<ACharacter>(TargetPawn);
			const float HeightAlpha = TargetCharacter && TargetCharacter->bIsCrouched ? CrouchedBodySampleHeightAlpha : 0.35f;
			OutSamplePoints.Add(ActorLocation + FVector(0.0f, 0.0f, FMath::Clamp(HalfHeight * HeightAlpha, 18.0f, 65.0f)));

			const float LowerZ = -HalfHeight * 0.45f;
			const float MidZ = 0.0f;
			const float UpperZ = HalfHeight * 0.55f;
			OutSamplePoints.Add(ActorLocation + FVector(0.0f, 0.0f, LowerZ));
			OutSamplePoints.Add(ActorLocation + FVector(0.0f, 0.0f, MidZ));
			OutSamplePoints.Add(ActorLocation + FVector(0.0f, 0.0f, UpperZ));

			const FVector VisionRight = VisionOriginComponent
				? VisionOriginComponent->GetRightVector().GetSafeNormal()
				: (GetOwner() ? GetOwner()->GetActorRightVector().GetSafeNormal() : FVector::ZeroVector);
			constexpr float SideSampleRadiusAlpha = 0.65f;
			const float SideOffset = Radius * SideSampleRadiusAlpha;
			if (!VisionRight.IsNearlyZero() && SideOffset > KINDA_SMALL_NUMBER)
			{
				const FVector MidHeightOffset(0.0f, 0.0f, MidZ);
				OutSamplePoints.Add(ActorLocation + MidHeightOffset + VisionRight * SideOffset);
				OutSamplePoints.Add(ActorLocation + MidHeightOffset - VisionRight * SideOffset);
			}
			return;
		}
	}

	OutSamplePoints.Add(TargetActor->GetActorLocation());
}
