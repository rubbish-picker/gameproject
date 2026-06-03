#include "CampusInteractionTraceComponent.h"

#include "CampusDoorComponent.h"
#include "Camera/CameraComponent.h"
#include "CampusInteractableComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

UCampusInteractionTraceComponent::UCampusInteractionTraceComponent()
	: TraceDistance(350.0f)
	, TraceChannel(ECC_Visibility)
	, bAllowNearbyFallback(true)
	, NearbyInteractionRadius(120.0f)
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCampusInteractionTraceComponent::BeginPlay()
{
	Super::BeginPlay();
	UpdateFocusedInteractable();
}

void UCampusInteractionTraceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateFocusedInteractable();
}

FText UCampusInteractionTraceComponent::GetFocusedInteractionText() const
{
	if (!FocusedInteractable)
	{
		return FText::GetEmpty();
	}

	if (const AActor* FocusedActor = FocusedInteractable->GetOwner())
	{
		if (const UCampusDoorComponent* DoorComponent = FocusedActor->FindComponentByClass<UCampusDoorComponent>())
		{
			return DoorComponent->GetInteractionTextFor(GetOwner());
		}
	}

	return FocusedInteractable->InteractionText;
}

bool UCampusInteractionTraceComponent::TryInteract()
{
	if (!FocusedInteractable)
	{
		return false;
	}

	if (FocusedInteractable->bRequireDirectTrace && !bFocusedInteractableIsDirectTrace)
	{
		return false;
	}

	return FocusedInteractable->Interact(GetOwner());
}

void UCampusInteractionTraceComponent::UpdateFocusedInteractable()
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		SetFocusedInteractable(nullptr);
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	if (!GetTraceView(ViewLocation, ViewRotation))
	{
		SetFocusedInteractable(nullptr);
		return;
	}

	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * TraceDistance;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CampusInteractionTrace), false, Owner);
	FHitResult Hit;

	UCampusInteractableComponent* NewInteractable = nullptr;
	bool bWasDirectTrace = false;
	if (UWorld* World = GetWorld(); World && World->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, TraceChannel, QueryParams))
	{
		if (AActor* HitActor = Hit.GetActor())
		{
			NewInteractable = HitActor->FindComponentByClass<UCampusInteractableComponent>();
			if (NewInteractable && !NewInteractable->CanInteract(Owner))
			{
				NewInteractable = nullptr;
			}
			else if (NewInteractable)
			{
				bWasDirectTrace = true;
			}
		}
	}

	if (!NewInteractable && bAllowNearbyFallback)
	{
		NewInteractable = FindNearbyInteractable(Owner);
	}

	bFocusedInteractableIsDirectTrace = bWasDirectTrace && NewInteractable != nullptr;
	SetFocusedInteractable(NewInteractable);
}

UCampusInteractableComponent* UCampusInteractionTraceComponent::FindNearbyInteractable(AActor* Owner) const
{
	if (!Owner || NearbyInteractionRadius <= 0.0f)
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);

	UCampusInteractableComponent* BestInteractable = nullptr;
	float BestDistanceSquared = TNumericLimits<float>::Max();
	int32 BestPriority = TNumericLimits<int32>::Lowest();
	const FVector OwnerLocation = Owner->GetActorLocation();
	for (AActor* Actor : AllActors)
	{
		if (!Actor || Actor == Owner)
		{
			continue;
		}

		UCampusInteractableComponent* Candidate = Actor->FindComponentByClass<UCampusInteractableComponent>();
		if (!Candidate || !Candidate->CanInteract(Owner))
		{
			continue;
		}

		const float EffectiveRadius = Candidate->NearbyInteractionRadiusOverride > 0.0f
			? Candidate->NearbyInteractionRadiusOverride
			: NearbyInteractionRadius;
		if (EffectiveRadius <= 0.0f)
		{
			continue;
		}

		const float DistanceSquared = FVector::DistSquared(OwnerLocation, Actor->GetActorLocation());
		if (DistanceSquared > FMath::Square(EffectiveRadius))
		{
			continue;
		}

		const int32 CandidatePriority = Candidate->NearbyInteractionPriority;
		if (!BestInteractable
			|| CandidatePriority > BestPriority
			|| (CandidatePriority == BestPriority && DistanceSquared < BestDistanceSquared))
		{
			BestDistanceSquared = DistanceSquared;
			BestPriority = CandidatePriority;
			BestInteractable = Candidate;
		}
	}

	return BestInteractable;
}

void UCampusInteractionTraceComponent::SetFocusedInteractable(UCampusInteractableComponent* NewInteractable)
{
	if (FocusedInteractable == NewInteractable)
	{
		return;
	}

	UCampusInteractableComponent* OldInteractable = FocusedInteractable;
	FocusedInteractable = NewInteractable;
	if (!FocusedInteractable)
	{
		bFocusedInteractableIsDirectTrace = false;
	}
	OnFocusedInteractableChanged.Broadcast(OldInteractable, FocusedInteractable);
}

bool UCampusInteractionTraceComponent::GetTraceView(FVector& OutLocation, FRotator& OutRotation) const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return false;
	}

	if (const UCameraComponent* Camera = Owner->FindComponentByClass<UCameraComponent>())
	{
		OutLocation = Camera->GetComponentLocation();
		OutRotation = Camera->GetComponentRotation();
		return true;
	}

	const APawn* PawnOwner = Cast<APawn>(Owner);
	const AController* Controller = PawnOwner ? PawnOwner->GetController() : nullptr;
	if (Controller)
	{
		Controller->GetPlayerViewPoint(OutLocation, OutRotation);
		return true;
	}

	OutLocation = Owner->GetActorLocation();
	OutRotation = Owner->GetActorRotation();
	return true;
}
